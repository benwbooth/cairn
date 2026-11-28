//! Fast on-demand snapshot browsing via a persistent read-only `restic mount`.
//!
//! Spawning a fresh `restic ls` on every folder click pays cold `rclone` start,
//! cloud auth/TLS, scrypt key derivation, and index loading every single time
//! (2-5s per click on B2/S3/Drive). Keeping one read-only `restic mount --no-lock`
//! alive per repository while browsing amortizes that cost to ONCE, making
//! subsequent subfolder expansions near-instant (~5-20ms) and letting users open
//! snapshots directly in Grove.
//!
//! Gracefully falls back to `restic ls` on Windows or systems without FUSE.

use crate::config::{Config, Repo};
use crate::hearth::HearthDriveEnv;
use crate::paths;
use crate::restic::SnapshotNode;
use anyhow::{bail, Result};
use chrono::{DateTime, Utc};
use parking_lot::Mutex;
use std::collections::HashMap;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::{Child, Command, Stdio};
use std::sync::OnceLock;
use std::time::{Duration, Instant};

struct MountEntry {
    mount_point: PathBuf,
    child: Child,
    _hearth_guard: Option<HearthDriveEnv>,
    last_used: Instant,
}

static MOUNTS: OnceLock<Mutex<HashMap<String, MountEntry>>> = OnceLock::new();
static MOUNT_INIT_LOCK: OnceLock<Mutex<()>> = OnceLock::new();
static REAPER_STARTED: OnceLock<()> = OnceLock::new();

fn mounts() -> &'static Mutex<HashMap<String, MountEntry>> {
    MOUNTS.get_or_init(|| Mutex::new(HashMap::new()))
}

fn init_lock() -> &'static Mutex<()> {
    MOUNT_INIT_LOCK.get_or_init(|| Mutex::new(()))
}

const IDLE_TIMEOUT: Duration = Duration::from_secs(600);

fn ensure_reaper() {
    REAPER_STARTED.get_or_init(|| {
        std::thread::Builder::new()
            .name("cairn-mount-reaper".into())
            .spawn(|| loop {
                std::thread::sleep(Duration::from_secs(30));
                let mut map = mounts().lock();
                let expired: Vec<String> = map
                    .iter()
                    .filter(|(_, e)| e.last_used.elapsed() > IDLE_TIMEOUT)
                    .map(|(k, _)| k.clone())
                    .collect();
                for k in expired {
                    if let Some(entry) = map.remove(&k) {
                        teardown_entry(entry);
                    }
                }
            })
            .ok();
    });
}

#[cfg(target_os = "linux")]
pub fn fuse_available() -> bool {
    if std::env::var_os("CAIRN_NO_FUSE").is_some() {
        return false;
    }
    Path::new("/dev/fuse").exists()
        && (Command::new("fusermount3")
            .arg("--version")
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .status()
            .map(|s| s.success())
            .unwrap_or(false)
            || Command::new("fusermount")
                .arg("--version")
                .stdin(Stdio::null())
                .stdout(Stdio::null())
                .stderr(Stdio::null())
                .status()
                .map(|s| s.success())
                .unwrap_or(false))
}

#[cfg(target_os = "macos")]
pub fn fuse_available() -> bool {
    if std::env::var_os("CAIRN_NO_FUSE").is_some() {
        return false;
    }
    [
        "/Library/Filesystems/macfuse.fs",
        "/Library/Filesystems/osxfuse.fs",
        "/Library/Application Support/fuse-t",
        "/usr/local/lib/libfuse-t.dylib",
        "/opt/homebrew/lib/libfuse-t.dylib",
    ]
    .iter()
    .any(|p| Path::new(p).exists())
}

#[cfg(not(any(target_os = "linux", target_os = "macos")))]
pub fn fuse_available() -> bool {
    false
}

fn unmount_path(mp: &Path) {
    #[cfg(target_os = "linux")]
    {
        let _ = Command::new("fusermount3")
            .args(["-u", "-z"])
            .arg(mp)
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .status();
        let _ = Command::new("fusermount")
            .args(["-u", "-z"])
            .arg(mp)
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .status();
    }
    #[cfg(target_os = "macos")]
    {
        let _ = Command::new("umount")
            .arg(mp)
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .status();
    }
    let _ = fs::remove_dir(mp);
}

fn teardown_entry(mut entry: MountEntry) {
    unmount_path(&entry.mount_point);
    let _ = entry.child.kill();
    let _ = entry.child.wait();
}

/// Unmount all active Cairn FUSE browse mounts (called cleanly on exit).
pub fn unmount_all() {
    let mut map = mounts().lock();
    for (_, entry) in map.drain() {
        teardown_entry(entry);
    }
}

/// Ensure a read-only FUSE mount is active for `repo`, returning its mountpoint.
pub fn ensure_mounted(cfg: &Config, repo: &Repo) -> Result<PathBuf> {
    if !fuse_available() {
        bail!("FUSE not available");
    }
    ensure_reaper();

    // Fast path: already mounted and alive
    {
        let mut map = mounts().lock();
        if let Some(entry) = map.get_mut(&repo.id) {
            let alive = entry.child.try_wait().ok().flatten().is_none();
            if alive && entry.mount_point.join("ids").is_dir() {
                entry.last_used = Instant::now();
                return Ok(entry.mount_point.clone());
            }
            if let Some(dead) = map.remove(&repo.id) {
                teardown_entry(dead);
            }
        }
    }

    // Serialize mount creation so concurrent expansions share a single mount
    let _init_guard = init_lock().lock();
    {
        let mut map = mounts().lock();
        if let Some(entry) = map.get_mut(&repo.id) {
            let alive = entry.child.try_wait().ok().flatten().is_none();
            if alive && entry.mount_point.join("ids").is_dir() {
                entry.last_used = Instant::now();
                return Ok(entry.mount_point.clone());
            }
            if let Some(dead) = map.remove(&repo.id) {
                teardown_entry(dead);
            }
        }
    }

    let mp = paths::runtime_dir().join("mounts").join(&repo.id);
    unmount_path(&mp);
    fs::create_dir_all(&mp)?;

    let pw = crate::secrets::get_password(repo)?;
    let (mut cmd, hearth_guard) = crate::restic::build_command(cfg, repo, &pw)?;
    cmd.args([
        "mount",
        "--no-lock",
        "--path-template",
        "ids/%I",
        "--path-template",
        "ids/%i",
    ])
    .arg(&mp)
    .stdout(Stdio::null())
    .stderr(Stdio::piped());

    let mut child = cmd.spawn()?;

    // Wait up to 20s for `<mp>/ids` to become readable
    let deadline = Instant::now() + Duration::from_secs(20);
    while Instant::now() < deadline {
        if let Ok(Some(_status)) = child.try_wait() {
            let mut err_s = String::new();
            if let Some(mut se) = child.stderr.take() {
                use std::io::Read;
                let _ = se.read_to_string(&mut err_s);
            }
            unmount_path(&mp);
            bail!(
                "restic mount exited early: {}",
                err_s.lines().next().unwrap_or("unknown error")
            );
        }
        if mp.join("ids").is_dir() {
            let mut map = mounts().lock();
            map.insert(
                repo.id.clone(),
                MountEntry {
                    mount_point: mp.clone(),
                    child,
                    _hearth_guard: hearth_guard,
                    last_used: Instant::now(),
                },
            );
            return Ok(mp);
        }
        std::thread::sleep(Duration::from_millis(80));
    }

    let _ = child.kill();
    let _ = child.wait();
    unmount_path(&mp);
    bail!("Timed out waiting for restic mount")
}

/// Resolve the local mounted path for a snapshot directory (also usable for "Open in Files").
pub fn snapshot_dir_path(cfg: &Config, repo: &Repo, snapshot_id: &str, dir_path: &str) -> Result<PathBuf> {
    let mp = ensure_mounted(cfg, repo)?;
    let ids = mp.join("ids");
    let short: String = snapshot_id.chars().take(8).collect();
    let snap_root = if ids.join(snapshot_id).is_dir() {
        ids.join(snapshot_id)
    } else if ids.join(&short).is_dir() {
        ids.join(&short)
    } else {
        bail!("Snapshot {short} not found in mount");
    };
    let clean = dir_path.trim().trim_start_matches('/');
    Ok(if clean.is_empty() {
        snap_root
    } else {
        snap_root.join(clean)
    })
}

/// List immediate children of `dir_path` inside `snapshot_id` via the active FUSE mount.
pub fn ls_mounted(
    cfg: &Config,
    repo: &Repo,
    snapshot_id: &str,
    dir_path: &str,
) -> Result<Vec<SnapshotNode>> {
    let target = snapshot_dir_path(cfg, repo, snapshot_id, dir_path)?;
    let clean_prefix = dir_path.trim().trim_matches('/');

    let mut nodes = Vec::new();
    for entry in fs::read_dir(&target)? {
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
        let full_path = if clean_prefix.is_empty() {
            format!("/{name}")
        } else {
            format!("/{clean_prefix}/{name}")
        };
        nodes.push(SnapshotNode {
            name,
            path: full_path,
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
