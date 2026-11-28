//! Cross-platform live progress files so GUI, CLI, and scheduled runs share
//! real-time backup progress and cancellation.

use crate::paths;
use anyhow::{bail, Result};
use serde::{Deserialize, Serialize};
use std::fs;
use std::path::PathBuf;

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct LiveOp {
    pub op_id: i64,
    pub pid: u32,
    pub kind: String,
    pub repo_id: String,
    pub plan_id: Option<String>,
    pub trigger: String,
    pub phase: String,
    pub percent_done: f64,
    pub files_done: u64,
    pub total_files: u64,
    pub bytes_done: u64,
    pub total_bytes: u64,
    pub seconds_elapsed: u64,
    pub seconds_remaining: Option<u64>,
    pub current_file: String,
    pub updated_at: i64,
}

fn op_path(op_id: i64) -> PathBuf {
    paths::live_dir().join(format!("op-{op_id}.json"))
}

pub fn write_live(op: &LiveOp) {
    let dir = paths::live_dir();
    if fs::create_dir_all(&dir).is_err() {
        return;
    }
    let path = op_path(op.op_id);
    let tmp = dir.join(format!("op-{}.json.tmp", op.op_id));
    if let Ok(data) = serde_json::to_vec(op) {
        if fs::write(&tmp, data).is_ok() {
            let _ = fs::rename(&tmp, &path);
        }
    }
}

pub fn remove_live(op_id: i64) {
    let _ = fs::remove_file(op_path(op_id));
}

pub fn pid_alive(pid: u32) -> bool {
    if pid == 0 {
        return false;
    }
    #[cfg(unix)]
    {
        unsafe { libc::kill(pid as libc::pid_t, 0) == 0 }
    }
    #[cfg(target_os = "windows")]
    {
        std::process::Command::new("tasklist")
            .args(["/FI", &format!("PID eq {pid}"), "/NH"])
            .output()
            .map(|o| String::from_utf8_lossy(&o.stdout).contains(&pid.to_string()))
            .unwrap_or(false)
    }
}

pub fn list_live() -> Vec<LiveOp> {
    let dir = paths::live_dir();
    let Ok(rd) = fs::read_dir(&dir) else {
        return Vec::new();
    };
    let mut out = Vec::new();
    for entry in rd.flatten() {
        let p = entry.path();
        if p.extension().and_then(|e| e.to_str()) != Some("json") {
            continue;
        }
        let Ok(raw) = fs::read_to_string(&p) else {
            continue;
        };
        let Ok(op) = serde_json::from_str::<LiveOp>(&raw) else {
            let _ = fs::remove_file(&p);
            continue;
        };
        if pid_alive(op.pid) {
            out.push(op);
        } else {
            let _ = fs::remove_file(&p);
        }
    }
    out.sort_by_key(|o| o.op_id);
    out
}

pub fn cancel_op(op_id: i64) -> Result<()> {
    let active = list_live();
    let Some(op) = active.into_iter().find(|o| o.op_id == op_id) else {
        bail!("Operation #{op_id} is no longer running.");
    };
    #[cfg(unix)]
    {
        let rc = unsafe { libc::kill(op.pid as libc::pid_t, libc::SIGTERM) };
        if rc != 0 {
            bail!("Couldn't signal process {} for operation #{op_id}.", op.pid);
        }
        Ok(())
    }
    #[cfg(target_os = "windows")]
    {
        let st = std::process::Command::new("taskkill")
            .args(["/PID", &op.pid.to_string(), "/T", "/F"])
            .status()?;
        if !st.success() {
            bail!("Couldn't stop process {} for operation #{op_id}.", op.pid);
        }
        Ok(())
    }
}
