//! Btrfs snapshot & restore management (Linux):
//! - Auto-detects mounted Btrfs filesystems & subvolumes (`/proc/mounts`)
//! - Creates instant (optionally read-only) Btrfs subvolume snapshots
//! - Lists snapshots, applies GFS retention (`btrfs subvolume delete`)
//! - Browses files directly inside any snapshot
//! - Restores files/folders via instant Copy-on-Write (`cp -a --reflink=auto`)
//!   or clones a snapshot back as a writable subvolume
//! - Records every operation in Cairn's shared SQLite history + Hearth notifications

use crate::config::{BtrfsPlan, Config};
use crate::db::{Db, OperationFinish};
use crate::notify;
use crate::restic::SnapshotNode;
use anyhow::{anyhow, bail, Context, Result};
use chrono::{DateTime, Datelike, NaiveDateTime, TimeZone, Timelike, Utc};
use serde::{Deserialize, Serialize};
use std::collections::BTreeSet;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct BtrfsMount {
    pub device: String,
    pub mount_point: String,
    pub subvol: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct BtrfsSnapshot {
    pub plan_id: String,
    pub name: String,
    pub path: String,
    pub created_at: String,
    pub read_only: bool,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct BtrfsOverview {
    pub available: bool,
    pub version: String,
    pub mounts: Vec<BtrfsMount>,
}

pub fn binary() -> String {
    std::env::var("CAIRN_BTRFS").unwrap_or_else(|_| "btrfs".into())
}

pub fn version() -> Option<String> {
    #[cfg(not(target_os = "linux"))]
    {
        None
    }
    #[cfg(target_os = "linux")]
    {
        let out = Command::new(binary())
            .arg("--version")
            .stdin(Stdio::null())
            .output()
            .ok()?;
        if !out.status.success() {
            return None;
        }
        String::from_utf8_lossy(&out.stdout)
            .lines()
            .next()
            .map(|s| s.trim().to_string())
    }
}

pub fn overview() -> BtrfsOverview {
    if std::env::var_os("CAIRN_DEMO").is_some() {
        return BtrfsOverview {
            available: true,
            version: version().unwrap_or_else(|| "btrfs-progs v6.11".into()),
            mounts: vec![
                BtrfsMount {
                    device: "/dev/nvme0n1p2".into(),
                    mount_point: "/".into(),
                    subvol: "/@".into(),
                },
                BtrfsMount {
                    device: "/dev/nvme0n1p2".into(),
                    mount_point: "/home".into(),
                    subvol: "/@home".into(),
                },
            ],
        };
    }
    #[cfg(not(target_os = "linux"))]
    {
        BtrfsOverview {
            available: false,
            version: String::new(),
            mounts: Vec::new(),
        }
    }
    #[cfg(target_os = "linux")]
    {
        let ver = version();
        let mounts = detect_mounts();
        BtrfsOverview {
            available: ver.is_some() && !mounts.is_empty(),
            version: ver.unwrap_or_default(),
            mounts,
        }
    }
}

#[cfg(target_os = "linux")]
pub fn detect_mounts() -> Vec<BtrfsMount> {
    let Ok(raw) = fs::read_to_string("/proc/mounts") else {
        return Vec::new();
    };
    let mut seen = BTreeSet::new();
    let mut out = Vec::new();
    for line in raw.lines() {
        let parts: Vec<&str> = line.split_whitespace().collect();
        if parts.len() < 4 || parts[2] != "btrfs" {
            continue;
        }
        let mp = unescape_mount(parts[1]);
        if mp.starts_with("/nix/store") || mp.starts_with("/run/") || !seen.insert(mp.clone()) {
            continue;
        }
        let subvol = parts[3]
            .split(',')
            .find_map(|o| o.strip_prefix("subvol="))
            .unwrap_or("/")
            .to_string();
        out.push(BtrfsMount {
            device: parts[0].to_string(),
            mount_point: mp,
            subvol,
        });
    }
    out.sort_by(|a, b| a.mount_point.cmp(&b.mount_point));
    out
}

#[cfg(target_os = "linux")]
fn unescape_mount(s: &str) -> String {
    s.replace("\\040", " ")
        .replace("\\011", "\t")
        .replace("\\012", "\n")
        .replace("\\134", "\\")
}

fn run_btrfs(use_pkexec: bool, args: &[&str]) -> Result<String> {
    #[cfg(not(target_os = "linux"))]
    {
        let _ = (use_pkexec, args);
        bail!("Btrfs snapshots are only supported on Linux.");
    }
    #[cfg(target_os = "linux")]
    {
        let mut cmd = if use_pkexec {
            let mut c = Command::new("pkexec");
            c.arg(binary());
            c
        } else {
            Command::new(binary())
        };
        let out = cmd
            .args(args)
            .stdin(Stdio::null())
            .output()
            .with_context(|| format!("running btrfs {}", args.join(" ")))?;
        let stdout = String::from_utf8_lossy(&out.stdout).into_owned();
        let stderr = String::from_utf8_lossy(&out.stderr).into_owned();
        if !out.status.success() {
            let msg = stderr
                .lines()
                .find(|l| !l.trim().is_empty())
                .or_else(|| stdout.lines().find(|l| !l.trim().is_empty()))
                .unwrap_or("btrfs command failed");
            bail!("{}", msg.trim());
        }
        Ok(stdout)
    }
}

/// Take a Btrfs snapshot for `plan`, record it in SQLite, and apply retention.
pub fn take_snapshot(cfg: &Config, plan: &BtrfsPlan, trigger: &str) -> Result<BtrfsSnapshot> {
    let db = Db::open()?;
    let op_id = db.start_operation(
        "btrfs_snapshot",
        &format!("btrfs:{}", plan.id),
        Some(&plan.id),
        None,
        trigger,
    )?;

    let now = Utc::now();
    let snap_name = format!("{}-{}", plan.id, now.format("%Y%m%d-%H%M%S"));
    let dest_dir = Path::new(&plan.snapshot_dir);
    let snap_path = dest_dir.join(&snap_name);

    if !dest_dir.exists() {
        if plan.use_pkexec {
            let _ = Command::new("pkexec")
                .args(["mkdir", "-p", &plan.snapshot_dir])
                .status();
        } else {
            let _ = fs::create_dir_all(dest_dir);
        }
    }

    let snap_path_s = snap_path.to_string_lossy().into_owned();
    let mut args = vec!["subvolume", "snapshot"];
    if plan.read_only {
        args.push("-r");
    }
    args.push(&plan.source_subvolume);
    args.push(&snap_path_s);

    match run_btrfs(plan.use_pkexec, &args) {
        Ok(out) => {
            let mut log = format!("Created Btrfs snapshot {snap_path_s}");
            if !out.trim().is_empty() {
                log.push('\n');
                log.push_str(out.trim());
            }
            // Apply retention policy
            if let Ok(pruned) = apply_retention(plan) {
                if pruned > 0 {
                    log.push_str(&format!("\nRetention removed {pruned} older snapshot(s)."));
                }
            }
            let _ = db.finish_operation(&OperationFinish {
                op_id,
                status: "success".into(),
                snapshot_id: Some(snap_name.clone()),
                files_new: 0,
                files_changed: 0,
                files_unmodified: 0,
                total_files: 0,
                bytes_added: 0,
                total_bytes: 0,
                percent_done: 1.0,
                summary_json: String::new(),
                log_text: log,
                error_message: String::new(),
            });
            if trigger == "scheduled" && cfg.settings.notify_success {
                notify::send(
                    &format!("Btrfs snapshot created: {}", plan.name),
                    &snap_name,
                    false,
                );
            }
            Ok(BtrfsSnapshot {
                plan_id: plan.id.clone(),
                name: snap_name,
                path: snap_path_s,
                created_at: now.to_rfc3339(),
                read_only: plan.read_only,
            })
        }
        Err(e) => {
            let msg = format!("{e:#}");
            let _ = db.finish_operation(&OperationFinish {
                op_id,
                status: "error".into(),
                snapshot_id: None,
                files_new: 0,
                files_changed: 0,
                files_unmodified: 0,
                total_files: 0,
                bytes_added: 0,
                total_bytes: 0,
                percent_done: 0.0,
                summary_json: String::new(),
                log_text: msg.clone(),
                error_message: msg.clone(),
            });
            if cfg.settings.notify_error {
                notify::send(&format!("Btrfs snapshot failed: {}", plan.name), &msg, true);
            }
            bail!("{msg}")
        }
    }
}

/// List snapshots belonging to `plan` inside `plan.snapshot_dir`.
pub fn list_snapshots(plan: &BtrfsPlan) -> Vec<BtrfsSnapshot> {
    if std::env::var_os("CAIRN_DEMO").is_some() {
        let now = Utc::now();
        return vec![
            BtrfsSnapshot {
                plan_id: plan.id.clone(),
                name: format!("{}-{}", plan.id, (now - chrono::Duration::hours(1)).format("%Y%m%d-%H%M%S")),
                path: format!("{}/{}-latest", plan.snapshot_dir, plan.id),
                created_at: (now - chrono::Duration::hours(1)).to_rfc3339(),
                read_only: plan.read_only,
            },
            BtrfsSnapshot {
                plan_id: plan.id.clone(),
                name: format!("{}-{}", plan.id, (now - chrono::Duration::hours(2)).format("%Y%m%d-%H%M%S")),
                path: format!("{}/{}-prev", plan.snapshot_dir, plan.id),
                created_at: (now - chrono::Duration::hours(2)).to_rfc3339(),
                read_only: plan.read_only,
            },
            BtrfsSnapshot {
                plan_id: plan.id.clone(),
                name: format!("{}-{}", plan.id, (now - chrono::Duration::days(1)).format("%Y%m%d-%H%M%S")),
                path: format!("{}/{}-yesterday", plan.snapshot_dir, plan.id),
                created_at: (now - chrono::Duration::days(1)).to_rfc3339(),
                read_only: plan.read_only,
            },
        ];
    }

    let prefix = format!("{}-", plan.id);
    let Ok(rd) = fs::read_dir(&plan.snapshot_dir) else {
        return Vec::new();
    };
    let mut snaps = Vec::new();
    for entry in rd.flatten() {
        let path = entry.path();
        if !path.is_dir() {
            continue;
        }
        let name = entry.file_name().to_string_lossy().into_owned();
        if !name.starts_with(&prefix) {
            continue;
        }
        let ts_str = &name[prefix.len()..];
        let created_at = parse_snap_time(ts_str)
            .map(|dt| dt.to_rfc3339())
            .or_else(|| {
                entry
                    .metadata()
                    .ok()
                    .and_then(|m| m.modified().ok())
                    .map(|st| DateTime::<Utc>::from(st).to_rfc3339())
            })
            .unwrap_or_default();
        snaps.push(BtrfsSnapshot {
            plan_id: plan.id.clone(),
            name,
            path: path.to_string_lossy().into_owned(),
            created_at,
            read_only: plan.read_only,
        });
    }
    snaps.sort_by(|a, b| b.created_at.cmp(&a.created_at));
    snaps
}

fn parse_snap_time(s: &str) -> Option<DateTime<Utc>> {
    let naive = NaiveDateTime::parse_from_str(s, "%Y%m%d-%H%M%S").ok()?;
    Some(Utc.from_utc_datetime(&naive))
}

/// Apply GFS retention (`keep_last`, `keep_hourly`, `keep_daily`, `keep_weekly`, `keep_monthly`)
/// to snapshots of `plan`, deleting expired ones via `btrfs subvolume delete`.
pub fn apply_retention(plan: &BtrfsPlan) -> Result<usize> {
    let snaps = list_snapshots(plan);
    let total_keep_rules = plan.keep_last
        + plan.keep_hourly
        + plan.keep_daily
        + plan.keep_weekly
        + plan.keep_monthly;
    if total_keep_rules == 0 || snaps.is_empty() {
        return Ok(0);
    }

    let keep = compute_retained_names(plan, &snaps);
    let mut deleted = 0usize;
    for s in snaps {
        if !keep.contains(&s.name) {
            run_btrfs(plan.use_pkexec, &["subvolume", "delete", &s.path])?;
            deleted += 1;
        }
    }
    Ok(deleted)
}

pub fn compute_retained_names(plan: &BtrfsPlan, snaps: &[BtrfsSnapshot]) -> BTreeSet<String> {
    let mut keep = BTreeSet::new();
    let mut hours = BTreeSet::new();
    let mut days = BTreeSet::new();
    let mut weeks = BTreeSet::new();
    let mut months = BTreeSet::new();

    // `snaps` is sorted newest-first
    for (idx, s) in snaps.iter().enumerate() {
        if (idx as u32) < plan.keep_last {
            keep.insert(s.name.clone());
        }
        let Ok(dt) = DateTime::parse_from_rfc3339(&s.created_at) else {
            keep.insert(s.name.clone());
            continue;
        };
        let dt = dt.with_timezone(&Utc);
        let hkey = (dt.year(), dt.ordinal(), dt.hour());
        if (hours.len() as u32) < plan.keep_hourly && hours.insert(hkey) {
            keep.insert(s.name.clone());
        }
        let dkey = (dt.year(), dt.ordinal());
        if (days.len() as u32) < plan.keep_daily && days.insert(dkey) {
            keep.insert(s.name.clone());
        }
        let iso = dt.iso_week();
        let wkey = (iso.year(), iso.week());
        if (weeks.len() as u32) < plan.keep_weekly && weeks.insert(wkey) {
            keep.insert(s.name.clone());
        }
        let mkey = (dt.year(), dt.month());
        if (months.len() as u32) < plan.keep_monthly && months.insert(mkey) {
            keep.insert(s.name.clone());
        }
    }
    keep
}

pub fn delete_snapshot(plan: &BtrfsPlan, snapshot_name: &str) -> Result<()> {
    let snap_path = Path::new(&plan.snapshot_dir).join(snapshot_name);
    if !snap_path.exists() {
        bail!("Snapshot '{}' not found.", snapshot_name);
    }
    let db = Db::open()?;
    let op_id = db.start_operation(
        "btrfs_delete",
        &format!("btrfs:{}", plan.id),
        Some(&plan.id),
        Some(snapshot_name),
        "manual",
    )?;
    let path_s = snap_path.to_string_lossy().into_owned();
    match run_btrfs(plan.use_pkexec, &["subvolume", "delete", &path_s]) {
        Ok(out) => {
            let _ = db.finish_operation(&OperationFinish {
                op_id,
                status: "success".into(),
                snapshot_id: Some(snapshot_name.to_string()),
                files_new: 0,
                files_changed: 0,
                files_unmodified: 0,
                total_files: 0,
                bytes_added: 0,
                total_bytes: 0,
                percent_done: 1.0,
                summary_json: String::new(),
                log_text: format!("Deleted Btrfs snapshot {path_s}\n{out}"),
                error_message: String::new(),
            });
            Ok(())
        }
        Err(e) => {
            let msg = format!("{e:#}");
            let _ = db.finish_operation(&OperationFinish {
                op_id,
                status: "error".into(),
                snapshot_id: Some(snapshot_name.to_string()),
                files_new: 0,
                files_changed: 0,
                files_unmodified: 0,
                total_files: 0,
                bytes_added: 0,
                total_bytes: 0,
                percent_done: 0.0,
                summary_json: String::new(),
                log_text: msg.clone(),
                error_message: msg.clone(),
            });
            bail!("{msg}")
        }
    }
}

/// Browse files directly inside a Btrfs snapshot folder.
pub fn ls_snapshot(plan: &BtrfsPlan, snapshot_name: &str, rel_dir: &str) -> Result<Vec<SnapshotNode>> {
    if std::env::var_os("CAIRN_DEMO").is_some() {
        return Ok(vec![
            SnapshotNode {
                name: "Documents".into(),
                path: "/Documents".into(),
                kind: "dir".into(),
                size: 0,
                mtime: Utc::now().to_rfc3339(),
            },
            SnapshotNode {
                name: "src".into(),
                path: "/src".into(),
                kind: "dir".into(),
                size: 0,
                mtime: Utc::now().to_rfc3339(),
            },
            SnapshotNode {
                name: ".bashrc".into(),
                path: "/.bashrc".into(),
                kind: "file".into(),
                size: 3_420,
                mtime: Utc::now().to_rfc3339(),
            },
        ]);
    }
    let root = PathBuf::from(&plan.snapshot_dir).join(snapshot_name);
    let clean_rel = rel_dir.trim().trim_start_matches('/');
    let target = if clean_rel.is_empty() {
        root.clone()
    } else {
        root.join(clean_rel)
    };
    let mut nodes = Vec::new();
    for entry in fs::read_dir(&target).with_context(|| format!("reading {}", target.display()))? {
        let Ok(entry) = entry else { continue };
        let name = entry.file_name().to_string_lossy().into_owned();
        let meta = entry.metadata().ok();
        let kind = match meta.as_ref() {
            Some(m) if m.is_dir() => "dir",
            Some(m) if m.file_type().is_symlink() => "symlink",
            _ => "file",
        };
        let size = meta.as_ref().map(|m| m.len()).unwrap_or(0);
        let mtime = meta
            .as_ref()
            .and_then(|m| m.modified().ok())
            .map(|st| DateTime::<Utc>::from(st).to_rfc3339())
            .unwrap_or_default();
        let rel_path = if clean_rel.is_empty() {
            format!("/{name}")
        } else {
            format!("/{clean_rel}/{name}")
        };
        nodes.push(SnapshotNode {
            name,
            path: rel_path,
            kind: kind.into(),
            size,
            mtime,
        });
    }
    nodes.sort_by(|a, b| {
        let a_dir = a.kind == "dir";
        let b_dir = b.kind == "dir";
        b_dir
            .cmp(&a_dir)
            .then_with(|| a.name.to_lowercase().cmp(&b.name.to_lowercase()))
    });
    Ok(nodes)
}

/// Restore selected files/folders (or the entire snapshot) via instant CoW reflink copy (`cp -a --reflink=auto`).
pub fn restore_files(
    plan: &BtrfsPlan,
    snapshot_name: &str,
    target_dir: &str,
    rel_paths: &[String],
) -> Result<i64> {
    if target_dir.trim().is_empty() {
        bail!("Choose a destination folder to restore into.");
    }
    let root = PathBuf::from(&plan.snapshot_dir).join(snapshot_name);
    if !root.exists() {
        bail!("Snapshot '{}' not found at {}", snapshot_name, root.display());
    }
    fs::create_dir_all(target_dir)?;

    let db = Db::open()?;
    let op_id = db.start_operation(
        "btrfs_restore",
        &format!("btrfs:{}", plan.id),
        Some(&plan.id),
        Some(snapshot_name),
        "manual",
    )?;

    let mut logs = Vec::new();
    let sources: Vec<PathBuf> = if rel_paths.is_empty() {
        vec![root.clone()]
    } else {
        rel_paths
            .iter()
            .map(|p| root.join(p.trim_start_matches('/')))
            .collect()
    };

    for src in sources {
        if !src.exists() {
            let err = format!("Path {} not found in snapshot", src.display());
            let _ = db.finish_operation(&OperationFinish {
                op_id,
                status: "error".into(),
                snapshot_id: Some(snapshot_name.to_string()),
                files_new: 0,
                files_changed: 0,
                files_unmodified: 0,
                total_files: 0,
                bytes_added: 0,
                total_bytes: 0,
                percent_done: 0.0,
                summary_json: String::new(),
                log_text: err.clone(),
                error_message: err.clone(),
            });
            bail!("{err}");
        }
        let mut cmd = if plan.use_pkexec {
            let mut c = Command::new("pkexec");
            c.arg("cp");
            c
        } else {
            Command::new("cp")
        };
        let out = cmd
            .args(["-a", "--reflink=auto"])
            .arg(&src)
            .arg(target_dir)
            .output()
            .with_context(|| format!("restoring {}", src.display()))?;
        if !out.status.success() {
            let err = String::from_utf8_lossy(&out.stderr).trim().to_string();
            let err = if err.is_empty() {
                "cp --reflink=auto restore failed".into()
            } else {
                err
            };
            let _ = db.finish_operation(&OperationFinish {
                op_id,
                status: "error".into(),
                snapshot_id: Some(snapshot_name.to_string()),
                files_new: 0,
                files_changed: 0,
                files_unmodified: 0,
                total_files: 0,
                bytes_added: 0,
                total_bytes: 0,
                percent_done: 0.0,
                summary_json: String::new(),
                log_text: err.clone(),
                error_message: err.clone(),
            });
            bail!("{err}");
        }
        logs.push(format!("Restored {} -> {target_dir}", src.display()));
    }

    db.finish_operation(&OperationFinish {
        op_id,
        status: "success".into(),
        snapshot_id: Some(snapshot_name.to_string()),
        files_new: 0,
        files_changed: 0,
        files_unmodified: 0,
        total_files: 0,
        bytes_added: 0,
        total_bytes: 0,
        percent_done: 1.0,
        summary_json: String::new(),
        log_text: logs.join("\n"),
        error_message: String::new(),
    })?;
    Ok(op_id)
}

/// Clone a read-only snapshot into a writable subvolume at `target_subvolume`
/// (safe alternative to live root rollback, usable immediately or at next boot).
pub fn clone_writable(plan: &BtrfsPlan, snapshot_name: &str, target_subvolume: &str) -> Result<()> {
    let snap_path = Path::new(&plan.snapshot_dir).join(snapshot_name);
    if !snap_path.exists() {
        bail!("Snapshot '{}' not found.", snapshot_name);
    }
    if target_subvolume.trim().is_empty() {
        bail!("Specify a destination subvolume path.");
    }
    let snap_s = snap_path.to_string_lossy().into_owned();
    run_btrfs(plan.use_pkexec, &["subvolume", "snapshot", &snap_s, target_subvolume.trim()])?;
    Ok(())
}

/// Helper to validate `btrfs` subvolume plan lookup.
pub fn find_plan<'a>(cfg: &'a Config, id: &str) -> Result<&'a BtrfsPlan> {
    cfg.btrfs_plan(id)
        .ok_or_else(|| anyhow!("Btrfs snapshot plan '{id}' not found."))
}
