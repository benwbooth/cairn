//! Restic execution engine: streaming `--json` progress, live state updates,
//! SQLite history recording, hooks, retention, snapshot browsing, restore,
//! maintenance (forget / prune / check / unlock / stats), and raw command runner.

use crate::config::{Config, Hook, Plan, Repo};
use crate::db::{CachedRepoStats, CachedSnapshot, Db, OperationFinish};
use crate::live::{self, LiveOp};
use crate::{hearth, notify, paths, rclone, secrets};
use anyhow::{anyhow, bail, Context, Result};
use chrono::Utc;
use serde::{Deserialize, Serialize};
use serde_json::{json, Value};
use std::io::{BufRead, BufReader};
use std::path::Path;
use std::process::{Command, Stdio};
use std::time::{Duration, Instant};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SnapshotNode {
    pub name: String,
    pub path: String,
    pub kind: String, // "dir" | "file" | "symlink"
    pub size: u64,
    pub mtime: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RepoTestResult {
    pub ok: bool,
    pub initialized: bool,
    pub message: String,
    pub remote_info: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct BackupOutcome {
    pub op_id: i64,
    pub status: String,
    pub snapshot_id: Option<String>,
    pub files_new: u64,
    pub files_changed: u64,
    pub files_unmodified: u64,
    pub total_files: u64,
    pub bytes_added: u64,
    pub total_bytes: u64,
    pub error: String,
}

pub fn binary(cfg: &Config) -> String {
    if !cfg.settings.restic_binary.trim().is_empty() {
        return cfg.settings.restic_binary.trim().to_string();
    }
    if let Ok(p) = std::env::var("CAIRN_RESTIC") {
        if !p.trim().is_empty() {
            return p;
        }
    }
    if let Some(bundled) = paths::find_bundled_tool("restic") {
        return bundled.to_string_lossy().into_owned();
    }
    "restic".into()
}

fn configure_background_cmd(cmd: &mut Command) {
    #[cfg(windows)]
    {
        use std::os::windows::process::CommandExt;
        cmd.creation_flags(0x0800_0000); // CREATE_NO_WINDOW
    }
    #[cfg(not(windows))]
    {
        let _ = cmd;
    }
}

pub fn version(cfg: &Config) -> Option<String> {
    let mut cmd = Command::new(binary(cfg));
    configure_background_cmd(&mut cmd);
    let out = cmd
        .arg("version")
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

pub(crate) fn build_command(
    cfg: &Config,
    repo: &Repo,
    password: &str,
) -> Result<(Command, Option<hearth::HearthDriveEnv>)> {
    base_command(cfg, repo, password)
}

fn base_command(
    cfg: &Config,
    repo: &Repo,
    password: &str,
) -> Result<(Command, Option<hearth::HearthDriveEnv>)> {
    let mut cmd = Command::new(binary(cfg));
    configure_background_cmd(&mut cmd);
    cmd.env("RESTIC_REPOSITORY", &repo.uri)
        .env("RESTIC_PASSWORD", password)
        .env("RESTIC_CACHE_DIR", paths::restic_cache_dir())
        .stdin(Stdio::null());

    let hearth_env = if repo.kind == "hearth_google" {
        let he = hearth::HearthDriveEnv::start(&repo.hearth_account_id)?;
        for (k, v) in he.env_vars() {
            cmd.env(k, v);
        }
        Some(he)
    } else {
        None
    };

    // Ensure restic finds user-configured or bundled rclone even when launched
    // from Finder / Start Menu / AppImage with a minimal PATH.
    let rclone_bin = rclone::binary(&cfg.settings.rclone_binary);
    if let Some(dir) = Path::new(&rclone_bin)
        .parent()
        .filter(|d| !d.as_os_str().is_empty())
    {
        let old = std::env::var("PATH").unwrap_or_default();
        #[cfg(windows)]
        const SEP: char = ';';
        #[cfg(not(windows))]
        const SEP: char = ':';
        cmd.env("PATH", format!("{}{SEP}{old}", dir.display()));
    }

    for (k, v) in &repo.env {
        if !k.trim().is_empty() {
            cmd.env(k.trim(), v);
        }
    }
    for flag in &repo.flags {
        if !flag.trim().is_empty() {
            cmd.arg(flag.trim());
        }
    }
    Ok((cmd, hearth_env))
}

/// Test connectivity to a repository (and its rclone / Hearth Google Drive remote),
/// distinguishing existing initialized repo vs. ready-to-initialize vs. error.
pub fn test_repo(cfg: &Config, repo: &Repo, password_override: Option<&str>) -> RepoTestResult {
    let mut remote_info = String::new();
    if repo.kind == "hearth_google" {
        match hearth::HearthDriveEnv::start(&repo.hearth_account_id) {
            Ok(he) => {
                match rclone::test_remote_with_env(
                    &cfg.settings.rclone_binary,
                    hearth::VIRTUAL_REMOTE,
                    he.env_vars(),
                ) {
                    Ok(info) => remote_info = info,
                    Err(e) => {
                        return RepoTestResult {
                            ok: false,
                            initialized: false,
                            message: format!("Google Drive ({}) failed: {e}", repo.hearth_email),
                            remote_info: String::new(),
                        };
                    }
                }
            }
            Err(e) => {
                return RepoTestResult {
                    ok: false,
                    initialized: false,
                    message: format!("{e}"),
                    remote_info: String::new(),
                };
            }
        }
    } else if repo.kind == "rclone" && !repo.rclone_remote.is_empty() {
        match rclone::test_remote(&cfg.settings.rclone_binary, &repo.rclone_remote) {
            Ok(info) => remote_info = info,
            Err(e) => {
                return RepoTestResult {
                    ok: false,
                    initialized: false,
                    message: format!("rclone remote '{}' failed: {e}", repo.rclone_remote),
                    remote_info: String::new(),
                };
            }
        }
    }

    let pw = match password_override.filter(|s| !s.is_empty()) {
        Some(p) => p.to_string(),
        None => match secrets::get_password(repo) {
            Ok(p) => p,
            Err(e) => {
                return RepoTestResult {
                    ok: false,
                    initialized: false,
                    message: e.to_string(),
                    remote_info,
                };
            }
        },
    };

    let (mut cmd, _hearth_guard) = match base_command(cfg, repo, &pw) {
        Ok(c) => c,
        Err(e) => {
            return RepoTestResult {
                ok: false,
                initialized: false,
                message: format!("{e}"),
                remote_info,
            };
        }
    };
    let out = match cmd.args(["cat", "config"]).output() {
        Ok(o) => o,
        Err(e) => {
            return RepoTestResult {
                ok: false,
                initialized: false,
                message: format!("Couldn't run restic: {e}"),
                remote_info,
            };
        }
    };

    if out.status.success() {
        return RepoTestResult {
            ok: true,
            initialized: true,
            message: "Existing restic repository verified.".into(),
            remote_info,
        };
    }

    let stderr = String::from_utf8_lossy(&out.stderr);
    let low = stderr.to_ascii_lowercase();
    if low.contains("is there a repository")
        || low.contains("no such file")
        || low.contains("does not exist")
        || low.contains("config file doesn't exist")
        || low.contains("repository does not exist")
    {
        return RepoTestResult {
            ok: true,
            initialized: false,
            message: "Destination reachable — no restic repository yet (ready to initialize).".into(),
            remote_info,
        };
    }

    if low.contains("wrong password") {
        return RepoTestResult {
            ok: false,
            initialized: true,
            message: "Repository exists, but the password is incorrect.".into(),
            remote_info,
        };
    }

    let last = stderr
        .lines()
        .rev()
        .find(|l| !l.trim().is_empty())
        .unwrap_or("Repository check failed");
    RepoTestResult {
        ok: false,
        initialized: false,
        message: last.trim().to_string(),
        remote_info,
    }
}

/// Initialize a new restic repository.
pub fn init_repo(cfg: &Config, repo: &Repo, password_override: Option<&str>) -> Result<i64> {
    let pw = match password_override.filter(|s| !s.is_empty()) {
        Some(p) => p.to_string(),
        None => secrets::get_password(repo)?,
    };
    let db = Db::open()?;
    let op_id = db.start_operation("init", &repo.id, None, None, "manual")?;

    // For local repos, ensure parent directory exists
    if repo.kind == "local" {
        let p = Path::new(&repo.uri);
        if let Some(parent) = p.parent() {
            let _ = std::fs::create_dir_all(parent);
        }
    }

    let (mut cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    let out = cmd
        .args(["init", "--json"])
        .output()
        .context("running restic init")?;
    let stdout = String::from_utf8_lossy(&out.stdout).into_owned();
    let stderr = String::from_utf8_lossy(&out.stderr).into_owned();
    let combined = combine_logs(&stdout, &stderr);

    if out.status.success() {
        db.finish_operation(&OperationFinish {
            op_id,
            status: "success".into(),
            snapshot_id: None,
            files_new: 0,
            files_changed: 0,
            files_unmodified: 0,
            total_files: 0,
            bytes_added: 0,
            total_bytes: 0,
            percent_done: 1.0,
            summary_json: stdout.trim().to_string(),
            log_text: combined,
            error_message: String::new(),
        })?;
        Ok(op_id)
    } else {
        let err = first_error(&stderr, "restic init failed");
        db.finish_operation(&OperationFinish {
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
            log_text: combined,
            error_message: err.clone(),
        })?;
        bail!("{err}")
    }
}

/// Refresh snapshots from restic and update SQLite cache.
pub fn refresh_snapshots(cfg: &Config, repo: &Repo) -> Result<Vec<CachedSnapshot>> {
    if std::env::var_os("CAIRN_DEMO").is_some() {
        let db = Db::open()?;
        return db.list_cached_snapshots(Some(&repo.id), None);
    }
    let pw = secrets::get_password(repo)?;
    let (mut cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    let out = cmd
        .args(["snapshots", "--json", "--no-lock"])
        .output()
        .context("running restic snapshots")?;
    if !out.status.success() {
        let stderr = String::from_utf8_lossy(&out.stderr);
        bail!("{}", first_error(&stderr, "restic snapshots failed"));
    }
    let raw: Value = serde_json::from_slice(&out.stdout).unwrap_or(Value::Array(Vec::new()));
    let mut snaps = Vec::new();
    if let Value::Array(arr) = raw {
        for item in arr {
            let snapshot_id = item["id"].as_str().unwrap_or_default().to_string();
            let short_id = item["short_id"]
                .as_str()
                .map(str::to_string)
                .unwrap_or_else(|| snapshot_id.chars().take(8).collect());
            let time = item["time"].as_str().unwrap_or_default().to_string();
            let hostname = item["hostname"].as_str().unwrap_or_default().to_string();
            let username = item["username"].as_str().unwrap_or_default().to_string();
            let paths: Vec<String> = item["paths"]
                .as_array()
                .map(|a| {
                    a.iter()
                        .filter_map(|v| v.as_str().map(str::to_string))
                        .collect()
                })
                .unwrap_or_default();
            let tags: Vec<String> = item["tags"]
                .as_array()
                .map(|a| {
                    a.iter()
                        .filter_map(|v| v.as_str().map(str::to_string))
                        .collect()
                })
                .unwrap_or_default();
            let plan_id = tags
                .iter()
                .find_map(|t| t.strip_prefix("cairn:plan:").map(str::to_string));
            let sum = &item["summary"];
            let total_files = sum["total_files_processed"].as_u64().unwrap_or(0);
            let total_bytes = sum["total_bytes_processed"].as_u64().unwrap_or(0);
            let bytes_added = sum["data_added"].as_u64().unwrap_or(0);
            snaps.push(CachedSnapshot {
                repo_id: repo.id.clone(),
                snapshot_id,
                short_id,
                time,
                hostname,
                username,
                paths,
                tags,
                plan_id,
                total_files,
                total_bytes,
                bytes_added,
            });
        }
    }
    snaps.sort_by(|a, b| b.time.cmp(&a.time));
    let db = Db::open()?;
    db.replace_snapshots(&repo.id, &snaps)?;
    Ok(snaps)
}

/// List immediate children of `dir_path` inside a snapshot (for the interactive tree browser).
/// Uses a persistent read-only `restic mount` when FUSE is available (near-instant subfolder
/// expansion after the first mount), falling back transparently to `restic ls --json --no-lock`.
pub fn ls_snapshot(
    cfg: &Config,
    repo: &Repo,
    snapshot_id: &str,
    dir_path: &str,
) -> Result<Vec<SnapshotNode>> {
    if std::env::var_os("CAIRN_DEMO").is_some() {
        return Ok(demo_ls_nodes(dir_path));
    }
    if crate::mount_browse::fuse_available() {
        if let Ok(nodes) = crate::mount_browse::ls_mounted(cfg, repo, snapshot_id, dir_path) {
            return Ok(nodes);
        }
    }
    let pw = secrets::get_password(repo)?;
    let (mut cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    cmd.args(["ls", "--json", "--no-lock", snapshot_id]);
    let clean = dir_path.trim().trim_end_matches('/');
    let arg_dir = if clean.is_empty() || clean == "/" {
        "/"
    } else {
        clean
    };
    cmd.arg(arg_dir);
    let out = cmd.output().context("running restic ls")?;
    if !out.status.success() {
        let stderr = String::from_utf8_lossy(&out.stderr);
        bail!("{}", first_error(&stderr, "restic ls failed"));
    }

    let prefix = if clean.is_empty() || clean == "/" {
        String::new()
    } else if clean.starts_with('/') {
        clean.to_string()
    } else {
        format!("/{clean}")
    };

    let mut nodes: Vec<SnapshotNode> = Vec::new();
    let mut seen = std::collections::BTreeSet::new();

    for line in String::from_utf8_lossy(&out.stdout).lines() {
        let Ok(v) = serde_json::from_str::<Value>(line) else {
            continue;
        };
        if v["struct_type"].as_str() != Some("node") && v["message_type"].as_str() != Some("node") {
            continue;
        }
        let path = v["path"].as_str().unwrap_or_default();
        if path.is_empty() || path == prefix || path == "/" {
            continue;
        }
        // Only direct children of prefix
        let rel = if prefix.is_empty() {
            path.trim_start_matches('/')
        } else if let Some(rest) = path.strip_prefix(&format!("{prefix}/")) {
            rest
        } else {
            continue;
        };
        if rel.is_empty() || rel.contains('/') {
            // If listing root, synthesize top-level path segments if needed
            if prefix.is_empty() {
                if let Some(first) = rel.split('/').next().filter(|s| !s.is_empty()) {
                    let top_path = format!("/{first}");
                    if seen.insert(top_path.clone()) {
                        nodes.push(SnapshotNode {
                            name: first.to_string(),
                            path: top_path,
                            kind: "dir".into(),
                            size: 0,
                            mtime: String::new(),
                        });
                    }
                }
            }
            continue;
        }
        if !seen.insert(path.to_string()) {
            continue;
        }
        nodes.push(SnapshotNode {
            name: v["name"].as_str().unwrap_or(rel).to_string(),
            path: path.to_string(),
            kind: v["type"].as_str().unwrap_or("file").to_string(),
            size: v["size"].as_u64().unwrap_or(0),
            mtime: v["mtime"].as_str().unwrap_or_default().to_string(),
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

fn demo_ls_nodes(dir_path: &str) -> Vec<SnapshotNode> {
    match dir_path.trim().trim_end_matches('/') {
        "" | "/" => vec![SnapshotNode {
            name: "home".into(),
            path: "/home".into(),
            kind: "dir".into(),
            size: 0,
            mtime: "2026-11-27T13:00:00Z".into(),
        }],
        "/home" => vec![SnapshotNode {
            name: "ben".into(),
            path: "/home/ben".into(),
            kind: "dir".into(),
            size: 0,
            mtime: "2026-11-27T13:00:00Z".into(),
        }],
        "/home/ben" => vec![
            SnapshotNode {
                name: "Documents".into(),
                path: "/home/ben/Documents".into(),
                kind: "dir".into(),
                size: 0,
                mtime: "2026-11-27T13:00:00Z".into(),
            },
            SnapshotNode {
                name: "src".into(),
                path: "/home/ben/src".into(),
                kind: "dir".into(),
                size: 0,
                mtime: "2026-11-27T12:45:00Z".into(),
            },
        ],
        _ => vec![
            SnapshotNode {
                name: "notes.md".into(),
                path: format!("{}/notes.md", dir_path.trim_end_matches('/')),
                kind: "file".into(),
                size: 18_432,
                mtime: "2026-11-27T12:12:00Z".into(),
            },
            SnapshotNode {
                name: "taxes-2026.pdf".into(),
                path: format!("{}/taxes-2026.pdf", dir_path.trim_end_matches('/')),
                kind: "file".into(),
                size: 2_451_200,
                mtime: "2026-11-20T09:15:00Z".into(),
            },
        ],
    }
}

/// Run a backup plan end-to-end: hooks -> backup -> cache refresh -> retention -> notify.
pub fn run_plan(
    cfg: &Config,
    plan: &Plan,
    trigger: &str,
    dry_run: bool,
    on_progress: Option<&dyn Fn(&LiveOp)>,
) -> Result<BackupOutcome> {
    let repo = cfg
        .repo(&plan.repo_id)
        .ok_or_else(|| anyhow!("Repository '{}' not found for plan '{}'", plan.repo_id, plan.name))?;
    let pw = secrets::get_password(repo)?;
    let db = Db::open()?;
    let op_id = db.start_operation("backup", &repo.id, Some(&plan.id), None, trigger)?;

    let mut live_state = LiveOp {
        op_id,
        pid: std::process::id(),
        kind: "backup".into(),
        repo_id: repo.id.clone(),
        plan_id: Some(plan.id.clone()),
        trigger: trigger.into(),
        phase: "Starting backup…".into(),
        updated_at: Utc::now().timestamp_millis(),
        ..Default::default()
    };
    live::write_live(&live_state);
    if let Some(cb) = on_progress {
        cb(&live_state);
    }

    let mut log_lines: Vec<String> = Vec::new();

    // 1. Pre-backup hooks
    if !dry_run {
        if let Err(e) = run_hooks(&plan.hooks, "before_backup", plan, repo, "starting", None, None, &mut log_lines) {
            let msg = format!("Pre-backup hook failed: {e}");
            finish_err(&db, op_id, &log_lines, &msg);
            if cfg.settings.notify_error {
                notify::send(&format!("Backup failed: {}", plan.name), &msg, true);
            }
            bail!("{msg}");
        }
    }

    // 2. Stale locks from a crashed run would make the backup fail.
    if !dry_run {
        if let Some(line) = unlock_stale(cfg, repo, &pw) {
            push_log(&mut log_lines, line);
        }
    }

    // 3. Build restic backup command
    let (mut cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    cmd.arg("backup").arg("--json");
    if dry_run {
        cmd.arg("--dry-run");
    }
    if plan.exclude_caches {
        cmd.arg("--exclude-caches");
    }
    if plan.one_file_system {
        cmd.arg("--one-file-system");
    }
    cmd.arg("--tag").arg(plan.plan_tag());
    for tag in &plan.tags {
        if tag != &plan.plan_tag() {
            cmd.arg("--tag").arg(tag);
        }
    }
    for ex in &plan.excludes {
        cmd.arg("--exclude").arg(ex);
    }
    for flag in &plan.flags {
        if !flag.trim().is_empty() {
            cmd.arg(flag.trim());
        }
    }
    for p in &plan.paths {
        cmd.arg(p);
    }

    cmd.stdout(Stdio::piped()).stderr(Stdio::piped());

    let mut child = match cmd.spawn() {
        Ok(c) => c,
        Err(e) => {
            let msg = format!("Couldn't start restic: {e}");
            finish_err(&db, op_id, &log_lines, &msg);
            bail!("{msg}");
        }
    };

    let child_pid = child.id();
    let _ = db.update_operation_pid(op_id, child_pid);
    live_state.pid = child_pid;
    live_state.phase = "Scanning files…".into();
    live::write_live(&live_state);

    let stderr_handle = child.stderr.take().map(|err| {
        std::thread::spawn(move || {
            let mut lines = Vec::new();
            for l in BufReader::new(err).lines().flatten() {
                lines.push(l);
            }
            lines
        })
    });

    let mut snapshot_id: Option<String> = None;
    let mut files_new = 0u64;
    let mut files_changed = 0u64;
    let mut files_unmodified = 0u64;
    let mut total_files = 0u64;
    let mut bytes_added = 0u64;
    let mut total_bytes = 0u64;
    let mut summary_json = String::new();
    let mut had_file_errors = false;
    let mut last_write = Instant::now() - Duration::from_secs(1);

    if let Some(stdout) = child.stdout.take() {
        for line in BufReader::new(stdout).lines().flatten() {
            let Ok(v) = serde_json::from_str::<Value>(&line) else {
                if !line.trim().is_empty() {
                    push_log(&mut log_lines, line);
                }
                continue;
            };
            match v["message_type"].as_str().unwrap_or("") {
                "status" => {
                    live_state.phase = "Backing up…".into();
                    live_state.percent_done = v["percent_done"].as_f64().unwrap_or(0.0);
                    live_state.files_done = v["files_done"].as_u64().unwrap_or(0);
                    live_state.total_files = v["total_files"].as_u64().unwrap_or(0);
                    live_state.bytes_done = v["bytes_done"].as_u64().unwrap_or(0);
                    live_state.total_bytes = v["total_bytes"].as_u64().unwrap_or(0);
                    live_state.seconds_elapsed = v["seconds_elapsed"].as_u64().unwrap_or(0);
                    live_state.seconds_remaining = v["seconds_remaining"].as_u64();
                    live_state.current_file = v["current_files"]
                        .as_array()
                        .and_then(|a| a.first())
                        .and_then(|s| s.as_str())
                        .unwrap_or("")
                        .to_string();
                    live_state.updated_at = Utc::now().timestamp_millis();
                    if last_write.elapsed() >= Duration::from_millis(200) {
                        live::write_live(&live_state);
                        if let Some(cb) = on_progress {
                            cb(&live_state);
                        }
                        last_write = Instant::now();
                    }
                }
                "summary" => {
                    // restic reports a snapshot id even with --dry-run, but
                    // nothing was written, so there is no snapshot to show.
                    snapshot_id = if dry_run {
                        None
                    } else {
                        v["snapshot_id"].as_str().map(str::to_string)
                    };
                    files_new = v["files_new"].as_u64().unwrap_or(0);
                    files_changed = v["files_changed"].as_u64().unwrap_or(0);
                    files_unmodified = v["files_unmodified"].as_u64().unwrap_or(0);
                    total_files = v["total_files_processed"].as_u64().unwrap_or(0);
                    bytes_added = v["data_added"].as_u64().unwrap_or(0);
                    total_bytes = v["total_bytes_processed"].as_u64().unwrap_or(0);
                    summary_json = line.clone();
                    push_log(
                        &mut log_lines,
                        if dry_run {
                            format!(
                                "Dry run, nothing saved: {} new, {} changed, {} would be added",
                                files_new,
                                files_changed,
                                rclone::human_bytes(bytes_added)
                            )
                        } else {
                            format!(
                                "Snapshot {} saved: {} new, {} changed, {} added",
                                snapshot_id.as_deref().unwrap_or("-"),
                                files_new,
                                files_changed,
                                rclone::human_bytes(bytes_added)
                            )
                        },
                    );
                }
                "error" => {
                    had_file_errors = true;
                    let item = v["item"].as_str().unwrap_or("");
                    let msg = v["error"]["message"]
                        .as_str()
                        .or_else(|| v["message"].as_str())
                        .unwrap_or("error");
                    push_log(&mut log_lines, format!("ERROR {item}: {msg}"));
                }
                _ => {}
            }
        }
    }

    let status = child.wait()?;
    let stderr_lines = stderr_handle
        .and_then(|h| h.join().ok())
        .unwrap_or_default();
    for l in &stderr_lines {
        if !l.trim().is_empty() {
            push_log(&mut log_lines, l.clone());
        }
    }

    let exit_code = status.code().unwrap_or(-1);
    // Restic exit code 3 = completed with some unreadable file warnings
    let (op_status, err_msg) = if status.success() {
        if had_file_errors {
            ("warning".to_string(), "Completed with file read warnings".to_string())
        } else {
            ("success".to_string(), String::new())
        }
    } else if exit_code == 3 {
        ("warning".to_string(), "Completed with some unreadable files (exit 3)".to_string())
    } else if exit_code == -1 {
        ("cancelled".to_string(), "Cancelled by user".to_string())
    } else {
        let joined = stderr_lines.join("\n");
        ("error".to_string(), first_error(&joined, &format!("restic exited with status {exit_code}")))
    };

    db.finish_operation(&OperationFinish {
        op_id,
        status: op_status.clone(),
        snapshot_id: snapshot_id.clone(),
        files_new,
        files_changed,
        files_unmodified,
        total_files,
        bytes_added,
        total_bytes,
        percent_done: if op_status == "success" || op_status == "warning" {
            1.0
        } else {
            live_state.percent_done
        },
        summary_json,
        log_text: log_lines.join("\n"),
        error_message: err_msg.clone(),
    })?;

    if !dry_run && (op_status == "success" || op_status == "warning") {
        let _ = refresh_snapshots(cfg, repo);
        // Apply plan retention policy if configured
        if plan.retention.enabled && !plan.retention.to_restic_args().is_empty() {
            let _ = forget_plan(cfg, repo, plan, trigger);
        }
        let mut hook_logs = Vec::new();
        let _ = run_hooks(
            &plan.hooks,
            "on_success",
            plan,
            repo,
            &op_status,
            snapshot_id.as_deref(),
            None,
            &mut hook_logs,
        );
        let _ = run_hooks(
            &plan.hooks,
            "after_backup",
            plan,
            repo,
            &op_status,
            snapshot_id.as_deref(),
            None,
            &mut hook_logs,
        );
        if op_status == "warning" && cfg.settings.notify_error {
            notify::send(
                &format!("Backup finished with warnings: {}", plan.name),
                &err_msg,
                false,
            );
        } else if trigger == "scheduled" && cfg.settings.notify_success {
            notify::send(
                &format!("Backup complete: {}", plan.name),
                &format!(
                    "{} new, {} changed ({} added)",
                    files_new,
                    files_changed,
                    rclone::human_bytes(bytes_added)
                ),
                false,
            );
        }
    } else if !dry_run && op_status == "error" {
        let mut hook_logs = Vec::new();
        let _ = run_hooks(
            &plan.hooks,
            "on_error",
            plan,
            repo,
            "error",
            None,
            Some(&err_msg),
            &mut hook_logs,
        );
        let _ = run_hooks(
            &plan.hooks,
            "after_backup",
            plan,
            repo,
            "error",
            None,
            Some(&err_msg),
            &mut hook_logs,
        );
        if cfg.settings.notify_error {
            notify::send(&format!("Backup failed: {}", plan.name), &err_msg, true);
        }
    }

    Ok(BackupOutcome {
        op_id,
        status: op_status,
        snapshot_id,
        files_new,
        files_changed,
        files_unmodified,
        total_files,
        bytes_added,
        total_bytes,
        error: err_msg,
    })
}

/// Restore a whole snapshot or selected paths to `target_dir`.
pub fn restore_snapshot(
    cfg: &Config,
    repo: &Repo,
    snapshot_id: &str,
    target_dir: &str,
    includes: &[String],
    trigger: &str,
) -> Result<i64> {
    if target_dir.trim().is_empty() {
        bail!("Choose a target folder to restore into.");
    }
    let pw = secrets::get_password(repo)?;
    let db = Db::open()?;
    let op_id = db.start_operation("restore", &repo.id, None, Some(snapshot_id), trigger)?;

    let mut live_state = LiveOp {
        op_id,
        pid: std::process::id(),
        kind: "restore".into(),
        repo_id: repo.id.clone(),
        plan_id: None,
        trigger: trigger.into(),
        phase: "Restoring files…".into(),
        updated_at: Utc::now().timestamp_millis(),
        ..Default::default()
    };
    live::write_live(&live_state);

    let (mut cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    cmd.args(["restore", snapshot_id, "--target", target_dir, "--json"]);
    for inc in includes {
        if !inc.trim().is_empty() {
            cmd.arg("--include").arg(inc.trim());
        }
    }
    cmd.stdout(Stdio::piped()).stderr(Stdio::piped());

    let mut child = cmd.spawn().context("running restic restore")?;
    let child_pid = child.id();
    let _ = db.update_operation_pid(op_id, child_pid);
    live_state.pid = child_pid;
    live::write_live(&live_state);

    let stderr_handle = child.stderr.take().map(|err| {
        std::thread::spawn(move || BufReader::new(err).lines().flatten().collect::<Vec<_>>())
    });

    let mut log_lines = Vec::new();
    let mut total_files = 0u64;
    let mut total_bytes = 0u64;
    let mut summary_json = String::new();
    let mut last_write = Instant::now() - Duration::from_secs(1);

    if let Some(stdout) = child.stdout.take() {
        for line in BufReader::new(stdout).lines().flatten() {
            let Ok(v) = serde_json::from_str::<Value>(&line) else {
                if !line.trim().is_empty() {
                    push_log(&mut log_lines, line);
                }
                continue;
            };
            match v["message_type"].as_str().unwrap_or("") {
                "status" => {
                    live_state.percent_done = v["percent_done"].as_f64().unwrap_or(0.0);
                    live_state.files_done = v["files_restored"].as_u64().unwrap_or(0);
                    live_state.total_files = v["total_files"].as_u64().unwrap_or(0);
                    live_state.bytes_done = v["bytes_restored"].as_u64().unwrap_or(0);
                    live_state.total_bytes = v["total_bytes"].as_u64().unwrap_or(0);
                    live_state.seconds_elapsed = v["seconds_elapsed"].as_u64().unwrap_or(0);
                    live_state.updated_at = Utc::now().timestamp_millis();
                    if last_write.elapsed() >= Duration::from_millis(200) {
                        live::write_live(&live_state);
                        last_write = Instant::now();
                    }
                }
                "summary" => {
                    total_files = v["files_restored"].as_u64().unwrap_or(0);
                    total_bytes = v["bytes_restored"].as_u64().unwrap_or(0);
                    summary_json = line.clone();
                    push_log(
                        &mut log_lines,
                        format!(
                            "Restored {} files ({}) to {}",
                            total_files,
                            rclone::human_bytes(total_bytes),
                            target_dir
                        ),
                    );
                }
                _ => {}
            }
        }
    }

    let status = child.wait()?;
    let stderr_lines = stderr_handle.and_then(|h| h.join().ok()).unwrap_or_default();
    for l in &stderr_lines {
        if !l.trim().is_empty() {
            push_log(&mut log_lines, l.clone());
        }
    }

    if status.success() {
        db.finish_operation(&OperationFinish {
            op_id,
            status: "success".into(),
            snapshot_id: Some(snapshot_id.to_string()),
            files_new: 0,
            files_changed: 0,
            files_unmodified: 0,
            total_files,
            bytes_added: 0,
            total_bytes,
            percent_done: 1.0,
            summary_json,
            log_text: log_lines.join("\n"),
            error_message: String::new(),
        })?;
        Ok(op_id)
    } else {
        let err = first_error(&stderr_lines.join("\n"), "restic restore failed");
        finish_err(&db, op_id, &log_lines, &err);
        bail!("{err}")
    }
}

/// Apply a plan's retention policy via `restic forget`.
pub fn forget_plan(cfg: &Config, repo: &Repo, plan: &Plan, trigger: &str) -> Result<i64> {
    let args = plan.retention.to_restic_args();
    if args.is_empty() {
        bail!("No retention policy rules enabled for plan '{}'.", plan.name);
    }
    let pw = secrets::get_password(repo)?;
    let db = Db::open()?;
    let op_id = db.start_operation("forget", &repo.id, Some(&plan.id), None, trigger)?;
    let (mut cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    cmd.args(["forget", "--json", "--tag", &plan.plan_tag()]);
    for a in &args {
        cmd.arg(a);
    }
    if plan.retention.prune_after_forget {
        cmd.arg("--prune");
    }
    let out = cmd.output().context("running restic forget")?;
    let stdout = String::from_utf8_lossy(&out.stdout).into_owned();
    let stderr = String::from_utf8_lossy(&out.stderr).into_owned();
    let combined = combine_logs(&stdout, &stderr);
    if out.status.success() {
        db.finish_operation(&OperationFinish {
            op_id,
            status: "success".into(),
            snapshot_id: None,
            files_new: 0,
            files_changed: 0,
            files_unmodified: 0,
            total_files: 0,
            bytes_added: 0,
            total_bytes: 0,
            percent_done: 1.0,
            summary_json: stdout.trim().to_string(),
            log_text: combined,
            error_message: String::new(),
        })?;
        let _ = refresh_snapshots(cfg, repo);
        Ok(op_id)
    } else {
        let err = first_error(&stderr, "restic forget failed");
        finish_err(&db, op_id, &[combined], &err);
        bail!("{err}")
    }
}

/// Forget a single snapshot by ID.
pub fn forget_snapshot(cfg: &Config, repo: &Repo, snapshot_id: &str, prune: bool) -> Result<i64> {
    let pw = secrets::get_password(repo)?;
    let db = Db::open()?;
    let op_id = db.start_operation("forget", &repo.id, None, Some(snapshot_id), "manual")?;
    let (mut cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    cmd.args(["forget", snapshot_id]);
    if prune {
        cmd.arg("--prune");
    }
    let out = cmd.output().context("running restic forget")?;
    let stdout = String::from_utf8_lossy(&out.stdout).into_owned();
    let stderr = String::from_utf8_lossy(&out.stderr).into_owned();
    let combined = combine_logs(&stdout, &stderr);
    if out.status.success() {
        db.finish_operation(&OperationFinish {
            op_id,
            status: "success".into(),
            snapshot_id: Some(snapshot_id.to_string()),
            files_new: 0,
            files_changed: 0,
            files_unmodified: 0,
            total_files: 0,
            bytes_added: 0,
            total_bytes: 0,
            percent_done: 1.0,
            summary_json: String::new(),
            log_text: combined,
            error_message: String::new(),
        })?;
        let _ = refresh_snapshots(cfg, repo);
        Ok(op_id)
    } else {
        let err = first_error(&stderr, "restic forget failed");
        finish_err(&db, op_id, &[combined], &err);
        bail!("{err}")
    }
}

/// Clear locks left behind by a crashed or killed run, when the repository
/// asks for it (auto_unlock). Plain `restic unlock` only removes stale locks
/// (no longer refreshed, or from a process here that has exited), never one
/// held by a run in progress. Returns a line for the log when it did work.
fn unlock_stale(cfg: &Config, repo: &Repo, password: &str) -> Option<String> {
    if !repo.auto_unlock {
        return None;
    }
    let (mut cmd, _hearth_guard) = base_command(cfg, repo, password).ok()?;
    let out = cmd.arg("unlock").stdout(Stdio::piped()).stderr(Stdio::piped()).output().ok()?;
    let text = format!(
        "{}{}",
        String::from_utf8_lossy(&out.stdout),
        String::from_utf8_lossy(&out.stderr)
    );
    let text = text.trim();
    if !out.status.success() {
        return Some(format!("Removing stale locks failed: {text}"));
    }
    (!text.is_empty() && text.contains("removed")).then(|| format!("Removed stale locks: {text}"))
}

pub fn prune_repo(cfg: &Config, repo: &Repo, trigger: &str) -> Result<i64> {
    let mut args = vec!["prune".to_string()];
    if !repo.prune_policy.max_unused.trim().is_empty() {
        args.push("--max-unused".into());
        args.push(repo.prune_policy.max_unused.trim().to_string());
    }
    run_simple_repo_op(cfg, repo, "prune", &args, trigger)
}

pub fn check_repo(
    cfg: &Config,
    repo: &Repo,
    read_data_subset: Option<&str>,
    trigger: &str,
) -> Result<i64> {
    let mut args = vec!["check".to_string()];
    let sub = read_data_subset
        .unwrap_or(repo.check_policy.read_data_subset.as_str())
        .trim();
    if !sub.is_empty() {
        args.push(format!("--read-data-subset={sub}"));
    }
    run_simple_repo_op(cfg, repo, "check", &args, trigger)
}

pub fn unlock_repo(cfg: &Config, repo: &Repo, trigger: &str) -> Result<i64> {
    run_simple_repo_op(cfg, repo, "unlock", &["unlock".into()], trigger)
}

/// Fetch repository storage statistics (`restore-size` + `raw-data`) and cache them.
pub fn stats_repo(cfg: &Config, repo: &Repo) -> Result<CachedRepoStats> {
    if std::env::var_os("CAIRN_DEMO").is_some() {
        let db = Db::open()?;
        return db
            .get_repo_stats(&repo.id)?
            .ok_or_else(|| anyhow!("No demo stats"));
    }
    let pw = secrets::get_password(repo)?;
    let (mut raw_cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    let raw_out = raw_cmd
        .args(["stats", "--mode", "raw-data", "--json", "--no-lock"])
        .output()
        .context("running restic stats (raw-data)")?;
    if !raw_out.status.success() {
        let stderr = String::from_utf8_lossy(&raw_out.stderr);
        bail!("{}", first_error(&stderr, "restic stats failed"));
    }
    let raw_v: Value = serde_json::from_slice(&raw_out.stdout).unwrap_or(json!({}));
    let (mut restore_cmd, _hearth_guard2) = base_command(cfg, repo, &pw)?;
    let restore_out = restore_cmd
        .args(["stats", "--mode", "restore-size", "--json", "--no-lock"])
        .output()
        .ok();
    let restore_v: Value = restore_out
        .filter(|o| o.status.success())
        .and_then(|o| serde_json::from_slice(&o.stdout).ok())
        .unwrap_or(json!({}));

    let st = CachedRepoStats {
        repo_id: repo.id.clone(),
        total_size: raw_v["total_size"].as_u64().unwrap_or(0),
        total_file_count: restore_v["total_file_count"]
            .as_u64()
            .or_else(|| raw_v["total_blob_count"].as_u64())
            .unwrap_or(0),
        snapshots_count: raw_v["snapshots_count"]
            .as_u64()
            .or_else(|| restore_v["snapshots_count"].as_u64())
            .unwrap_or(0),
        raw_size: restore_v["total_size"].as_u64().unwrap_or(0),
        updated_at: Utc::now().timestamp_millis(),
    };
    let db = Db::open()?;
    db.save_repo_stats(&st)?;
    Ok(st)
}

/// Run an arbitrary restic command against a configured repository (Backrest-style Command Runner).
pub fn raw_command(cfg: &Config, repo: &Repo, args: &[String]) -> Result<(i32, String)> {
    if args.is_empty() {
        bail!("Provide a restic subcommand (e.g. snapshots, key list, diff <a..b>).");
    }
    let pw = secrets::get_password(repo)?;
    let db = Db::open()?;
    let op_id = db.start_operation("custom", &repo.id, None, None, "manual")?;
    let (mut cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    let out = cmd
        .args(args)
        .output()
        .context("running restic command")?;
    let stdout = String::from_utf8_lossy(&out.stdout).into_owned();
    let stderr = String::from_utf8_lossy(&out.stderr).into_owned();
    let combined = combine_logs(&stdout, &stderr);
    let code = out.status.code().unwrap_or(-1);
    db.finish_operation(&OperationFinish {
        op_id,
        status: if out.status.success() {
            "success".into()
        } else {
            "error".into()
        },
        snapshot_id: None,
        files_new: 0,
        files_changed: 0,
        files_unmodified: 0,
        total_files: 0,
        bytes_added: 0,
        total_bytes: 0,
        percent_done: 1.0,
        summary_json: String::new(),
        log_text: combined.clone(),
        error_message: if out.status.success() {
            String::new()
        } else {
            first_error(&stderr, &format!("restic exited with {code}"))
        },
    })?;
    Ok((code, combined))
}

fn run_simple_repo_op(
    cfg: &Config,
    repo: &Repo,
    kind: &str,
    args: &[String],
    trigger: &str,
) -> Result<i64> {
    let pw = secrets::get_password(repo)?;
    let db = Db::open()?;
    let op_id = db.start_operation(kind, &repo.id, None, None, trigger)?;
    let mut live_state = LiveOp {
        op_id,
        pid: std::process::id(),
        kind: kind.into(),
        repo_id: repo.id.clone(),
        plan_id: None,
        trigger: trigger.into(),
        phase: format!("Running {kind}…"),
        updated_at: Utc::now().timestamp_millis(),
        ..Default::default()
    };
    live::write_live(&live_state);

    let unlock_note = if kind == "prune" || kind == "check" {
        unlock_stale(cfg, repo, &pw)
    } else {
        None
    };

    let (mut cmd, _hearth_guard) = base_command(cfg, repo, &pw)?;
    let child = cmd
        .args(args)
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()
        .with_context(|| format!("running restic {kind}"))?;
    let _ = db.update_operation_pid(op_id, child.id());
    live_state.pid = child.id();
    live::write_live(&live_state);

    let out = child.wait_with_output()?;
    let stdout = String::from_utf8_lossy(&out.stdout).into_owned();
    let stderr = String::from_utf8_lossy(&out.stderr).into_owned();
    let mut combined = combine_logs(&stdout, &stderr);
    if let Some(note) = unlock_note {
        combined = format!("{note}\n{combined}");
    }

    if out.status.success() {
        db.finish_operation(&OperationFinish {
            op_id,
            status: "success".into(),
            snapshot_id: None,
            files_new: 0,
            files_changed: 0,
            files_unmodified: 0,
            total_files: 0,
            bytes_added: 0,
            total_bytes: 0,
            percent_done: 1.0,
            summary_json: String::new(),
            log_text: combined,
            error_message: String::new(),
        })?;
        Ok(op_id)
    } else {
        let err = first_error(&stderr, &format!("restic {kind} failed"));
        finish_err(&db, op_id, &[combined], &err);
        if trigger == "scheduled" && cfg.settings.notify_error {
            notify::send(&format!("Repository {kind} failed: {}", repo.name), &err, true);
        }
        bail!("{err}")
    }
}

#[allow(clippy::too_many_arguments)]
fn run_hooks(
    hooks: &[Hook],
    condition: &str,
    plan: &Plan,
    repo: &Repo,
    status: &str,
    snapshot_id: Option<&str>,
    error: Option<&str>,
    logs: &mut Vec<String>,
) -> Result<()> {
    for h in hooks.iter().filter(|h| h.condition == condition && !h.command.trim().is_empty()) {
        push_log(logs, format!("hook [{condition}]: {}", h.command));
        #[cfg(target_os = "windows")]
        let mut cmd = {
            let mut c = Command::new("cmd");
            c.args(["/C", &h.command]);
            c
        };
        #[cfg(not(target_os = "windows"))]
        let mut cmd = {
            let mut c = Command::new("sh");
            c.args(["-c", &h.command]);
            c
        };
        let out = cmd
            .env("CAIRN_PLAN", &plan.id)
            .env("CAIRN_PLAN_NAME", &plan.name)
            .env("CAIRN_REPO", &repo.id)
            .env("CAIRN_REPO_URI", &repo.uri)
            .env("CAIRN_STATUS", status)
            .env("CAIRN_SNAPSHOT", snapshot_id.unwrap_or(""))
            .env("CAIRN_ERROR", error.unwrap_or(""))
            .output()?;
        let s = combine_logs(
            &String::from_utf8_lossy(&out.stdout),
            &String::from_utf8_lossy(&out.stderr),
        );
        if !s.is_empty() {
            push_log(logs, s);
        }
        if !out.status.success() {
            bail!("command exited with {:?}", out.status.code());
        }
    }
    Ok(())
}

fn finish_err(db: &Db, op_id: i64, logs: &[String], err: &str) {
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
        log_text: logs.join("\n"),
        error_message: err.to_string(),
    });
}

fn push_log(logs: &mut Vec<String>, line: String) {
    if logs.len() < 500 {
        logs.push(line);
    }
}

fn combine_logs(stdout: &str, stderr: &str) -> String {
    let a = stdout.trim();
    let b = stderr.trim();
    match (a.is_empty(), b.is_empty()) {
        (true, true) => String::new(),
        (false, true) => a.to_string(),
        (true, false) => b.to_string(),
        (false, false) => format!("{a}\n{b}"),
    }
}

fn first_error(stderr: &str, fallback: &str) -> String {
    let mut best_json: Option<String> = None;
    let mut best_plain: Option<String> = None;
    for raw in stderr.lines() {
        let l = raw.trim();
        if l.is_empty() {
            continue;
        }
        if l.starts_with('{') {
            if let Ok(v) = serde_json::from_str::<Value>(l) {
                if let Some(msg) = v
                    .get("message")
                    .and_then(|m| m.as_str())
                    .or_else(|| v.pointer("/error/message").and_then(|m| m.as_str()))
                {
                    let clean = msg
                        .trim()
                        .trim_start_matches("Fatal: ")
                        .replace('\n', " ");
                    if !clean.is_empty() {
                        best_json = Some(clean);
                        continue;
                    }
                }
            }
        }
        if best_plain.is_none() {
            best_plain = Some(l.to_string());
        }
    }
    if let (Some(plain), Some(json_msg)) = (best_plain.as_deref(), best_json.as_deref()) {
        // Keep rclone root-cause line when restic wraps it as a generic 500 error.
        if plain.contains("ERROR") && json_msg.contains("500 Internal Server Error") {
            return plain.to_string();
        }
    }
    best_json
        .or(best_plain)
        .unwrap_or_else(|| fallback.to_string())
}
