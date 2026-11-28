//! systemd `--user` timer and service management for scheduled backups,
//! repository prunes, and integrity checks.
//!
//! Units are written to `~/.config/systemd/user/` (or `$CAIRN_SYSTEMD_DIR` in
//! tests) with the naming scheme:
//!   - `cairn-plan-<plan-id>.service` / `.timer`
//!   - `cairn-prune-<repo-id>.service` / `.timer`
//!   - `cairn-check-<repo-id>.service` / `.timer`

use crate::config::{BtrfsPlan, Config, Plan, Repo};
use crate::paths;
use anyhow::{bail, Result};
use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::PathBuf;
use std::process::{Command, Stdio};

pub fn scheduler_backend_name() -> &'static str {
    #[cfg(target_os = "macos")]
    {
        "macOS LaunchAgents (launchd)"
    }
    #[cfg(target_os = "windows")]
    {
        "Windows Task Scheduler"
    }
    #[cfg(not(any(target_os = "macos", target_os = "windows")))]
    {
        "systemd --user timers"
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct TimerStatus {
    pub unit: String,
    pub kind: String,
    pub target_id: String,
    pub target_name: String,
    pub calendar: String,
    pub summary: String,
    pub enabled: bool,
    pub active: bool,
    pub next_run: String,
    pub last_run: String,
    pub persistent: bool,
    pub timer_file: String,
    pub service_file: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SyncReport {
    pub enabled: Vec<String>,
    pub removed: Vec<String>,
    pub systemctl_used: bool,
    pub warnings: Vec<String>,
}

fn systemctl_disabled() -> bool {
    std::env::var_os("CAIRN_NO_SYSTEMCTL").is_some()
        || std::env::var_os("CAIRN_SYSTEMD_DIR").is_some()
        || std::env::var("DBUS_SESSION_BUS_ADDRESS")
            .map(|v| v == "disabled:")
            .unwrap_or(false)
}

/// Resolve the `cairn` executable path to embed in generated systemd services.
pub fn cairn_bin_path() -> String {
    if let Ok(p) = std::env::var("CAIRN_BIN") {
        if !p.trim().is_empty() {
            return p;
        }
    }
    if let Ok(exe) = std::env::current_exe() {
        return exe.to_string_lossy().into_owned();
    }
    "cairn".into()
}

fn current_path_env() -> String {
    std::env::var("PATH").unwrap_or_else(|_| {
        "/run/current-system/sw/bin:/usr/local/bin:/usr/bin:/bin".into()
    })
}

pub fn plan_unit_base(plan_id: &str) -> String {
    format!("cairn-plan-{plan_id}")
}

pub fn prune_unit_base(repo_id: &str) -> String {
    format!("cairn-prune-{repo_id}")
}

pub fn check_unit_base(repo_id: &str) -> String {
    format!("cairn-check-{repo_id}")
}

pub fn btrfs_unit_base(plan_id: &str) -> String {
    format!("cairn-btrfs-{plan_id}")
}

pub fn render_btrfs_service(plan: &BtrfsPlan, bin: &str) -> String {
    let path_env = current_path_env();
    format!(
        "[Unit]\n\
         Description=Cairn Btrfs snapshot: {name}\n\
         \n\
         [Service]\n\
         Type=oneshot\n\
         Nice=10\n\
         IOSchedulingClass=idle\n\
         Environment=\"PATH={path_env}\"\n\
         ExecStart={bin} btrfs snap --scheduled {id}\n",
        name = sanitize_desc(&plan.name),
        id = plan.id,
        bin = quote_exec(bin),
        path_env = path_env,
    )
}

pub fn render_btrfs_timer(plan: &BtrfsPlan, calendar: &str) -> String {
    let mut s = format!(
        "[Unit]\n\
         Description=Schedule for Cairn Btrfs snapshot: {name}\n\
         \n\
         [Timer]\n\
         OnCalendar={calendar}\n\
         Persistent={persistent}\n\
         Unit={unit}.service\n",
        name = sanitize_desc(&plan.name),
        calendar = calendar,
        persistent = if plan.schedule.persistent { "true" } else { "false" },
        unit = btrfs_unit_base(&plan.id),
    );
    if plan.schedule.randomized_delay_sec > 0 {
        s.push_str(&format!(
            "RandomizedDelaySec={}\n",
            plan.schedule.randomized_delay_sec
        ));
    }
    s.push_str("\n[Install]\nWantedBy=timers.target\n");
    s
}

pub fn render_plan_service(plan: &Plan, bin: &str) -> String {
    let path_env = current_path_env();
    format!(
        "[Unit]\n\
         Description=Cairn backup plan: {name}\n\
         After=network-online.target\n\
         Wants=network-online.target\n\
         \n\
         [Service]\n\
         Type=oneshot\n\
         Nice=10\n\
         IOSchedulingClass=idle\n\
         Environment=\"PATH={path_env}\"\n\
         ExecStart={bin} run --scheduled {id}\n",
        name = sanitize_desc(&plan.name),
        id = plan.id,
        bin = quote_exec(bin),
        path_env = path_env,
    )
}

pub fn render_plan_timer(plan: &Plan, calendar: &str) -> String {
    let mut s = format!(
        "[Unit]\n\
         Description=Schedule for Cairn backup plan: {name}\n\
         \n\
         [Timer]\n\
         OnCalendar={calendar}\n\
         Persistent={persistent}\n\
         Unit={unit}.service\n",
        name = sanitize_desc(&plan.name),
        calendar = calendar,
        persistent = if plan.schedule.persistent { "true" } else { "false" },
        unit = plan_unit_base(&plan.id),
    );
    if plan.schedule.randomized_delay_sec > 0 {
        s.push_str(&format!(
            "RandomizedDelaySec={}\n",
            plan.schedule.randomized_delay_sec
        ));
    }
    s.push_str("\n[Install]\nWantedBy=timers.target\n");
    s
}

pub fn render_maintenance_service(repo: &Repo, kind: &str, bin: &str) -> String {
    let path_env = current_path_env();
    let (label, subcmd) = if kind == "prune" {
        ("prune", format!("prune --scheduled {}", repo.id))
    } else {
        ("integrity check", format!("check --scheduled {}", repo.id))
    };
    format!(
        "[Unit]\n\
         Description=Cairn repository {label}: {name}\n\
         After=network-online.target\n\
         Wants=network-online.target\n\
         \n\
         [Service]\n\
         Type=oneshot\n\
         Nice=15\n\
         IOSchedulingClass=idle\n\
         Environment=\"PATH={path_env}\"\n\
         ExecStart={bin} {subcmd}\n",
        name = sanitize_desc(&repo.name),
        bin = quote_exec(bin),
        path_env = path_env,
    )
}

pub fn render_maintenance_timer(repo: &Repo, kind: &str, calendar: &str) -> String {
    let unit = if kind == "prune" {
        prune_unit_base(&repo.id)
    } else {
        check_unit_base(&repo.id)
    };
    let label = if kind == "prune" { "prune" } else { "check" };
    format!(
        "[Unit]\n\
         Description=Schedule for Cairn repository {label}: {name}\n\
         \n\
         [Timer]\n\
         OnCalendar={calendar}\n\
         Persistent=true\n\
         RandomizedDelaySec=600\n\
         Unit={unit}.service\n\
         \n\
         [Install]\n\
         WantedBy=timers.target\n",
        name = sanitize_desc(&repo.name),
    )
}

fn sanitize_desc(s: &str) -> String {
    s.replace(['\r', '\n'], " ")
}

fn quote_exec(s: &str) -> String {
    if s.contains(' ') {
        format!("\"{}\"", s.replace('"', "\\\""))
    } else {
        s.to_string()
    }
}

/// Validate a systemd `OnCalendar=` expression via `systemd-analyze calendar`
/// and return the normalized spec + next elapse timestamp.
pub fn validate_calendar(expr: &str) -> Result<(String, String)> {
    let expr = expr.trim();
    if expr.is_empty() {
        bail!("Calendar expression cannot be empty.");
    }
    let out = Command::new("systemd-analyze")
        .args(["calendar", expr])
        .stdin(Stdio::null())
        .output();
    match out {
        Ok(o) if o.status.success() => {
            let text = String::from_utf8_lossy(&o.stdout);
            let mut norm = expr.to_string();
            let mut next = String::new();
            for line in text.lines() {
                let l = line.trim();
                if let Some(rest) = l.strip_prefix("Normalized form:") {
                    norm = rest.trim().to_string();
                } else if let Some(rest) = l.strip_prefix("Next elapse:") {
                    next = rest.trim().to_string();
                } else if next.is_empty() {
                    if let Some(rest) = l.strip_prefix("From now:") {
                        next = rest.trim().to_string();
                    }
                }
            }
            Ok((norm, next))
        }
        Ok(o) => {
            let err = String::from_utf8_lossy(&o.stderr);
            let msg = err.lines().next().unwrap_or("Invalid systemd calendar expression");
            bail!("{}", msg.trim())
        }
        Err(_) => Ok((expr.to_string(), "systemd-analyze not found".into())),
    }
}

/// Synchronize `~/.config/systemd/user/cairn-*.{timer,service}` to match `cfg`.
pub fn sync_timers(cfg: &Config) -> Result<SyncReport> {
    let dir = paths::systemd_user_dir();
    fs::create_dir_all(&dir)?;
    let bin = cairn_bin_path();

    let mut desired: BTreeMap<String, (String, String)> = BTreeMap::new();
    for plan in &cfg.plans {
        if let Some(cal) = plan.schedule.to_on_calendar() {
            let base = plan_unit_base(&plan.id);
            desired.insert(
                base,
                (render_plan_service(plan, &bin), render_plan_timer(plan, &cal)),
            );
        }
    }
    for bp in &cfg.btrfs_plans {
        if let Some(cal) = bp.schedule.to_on_calendar() {
            let base = btrfs_unit_base(&bp.id);
            desired.insert(
                base,
                (render_btrfs_service(bp, &bin), render_btrfs_timer(bp, &cal)),
            );
        }
    }

    for repo in &cfg.repos {
        if repo.prune_policy.enabled && !repo.prune_policy.calendar.trim().is_empty() {
            let base = prune_unit_base(&repo.id);
            desired.insert(
                base,
                (
                    render_maintenance_service(repo, "prune", &bin),
                    render_maintenance_timer(repo, "prune", repo.prune_policy.calendar.trim()),
                ),
            );
        }
        if repo.check_policy.enabled && !repo.check_policy.calendar.trim().is_empty() {
            let base = check_unit_base(&repo.id);
            desired.insert(
                base,
                (
                    render_maintenance_service(repo, "check", &bin),
                    render_maintenance_timer(repo, "check", repo.check_policy.calendar.trim()),
                ),
            );
        }
    }

    // Find existing cairn-* units in systemd user dir
    let mut existing_bases: BTreeSet<String> = BTreeSet::new();
    if let Ok(rd) = fs::read_dir(&dir) {
        for e in rd.flatten() {
            let name = e.file_name().to_string_lossy().into_owned();
            if name.starts_with("cairn-plan-")
                || name.starts_with("cairn-prune-")
                || name.starts_with("cairn-check-")
                || name.starts_with("cairn-btrfs-")
            {
                if let Some(base) = name.strip_suffix(".timer").or_else(|| name.strip_suffix(".service")) {
                    existing_bases.insert(base.to_string());
                }
            }
        }
    }

    let mut report = SyncReport {
        enabled: Vec::new(),
        removed: Vec::new(),
        systemctl_used: !systemctl_disabled(),
        warnings: Vec::new(),
    };

    // Disable and remove obsolete units
    for old in existing_bases {
        if !desired.contains_key(&old) {
            let timer_name = format!("{old}.timer");
            if report.systemctl_used {
                let _ = run_systemctl(&["disable", "--now", &timer_name]);
            }
            let _ = fs::remove_file(dir.join(&timer_name));
            let _ = fs::remove_file(dir.join(format!("{old}.service")));
            report.removed.push(timer_name);
        }
    }

    // Write desired units
    for (base, (svc, tmr)) in &desired {
        write_if_changed(&dir.join(format!("{base}.service")), svc)?;
        write_if_changed(&dir.join(format!("{base}.timer")), tmr)?;
        report.enabled.push(format!("{base}.timer"));
    }

    if report.systemctl_used {
        if let Err(e) = run_systemctl(&["daemon-reload"]) {
            report.warnings.push(format!("systemctl daemon-reload: {e}"));
        } else {
            for base in desired.keys() {
                let timer_name = format!("{base}.timer");
                if let Err(e) = run_systemctl(&["enable", "--now", &timer_name]) {
                    report.warnings.push(format!("enable {timer_name}: {e}"));
                }
            }
        }
    }

    Ok(report)
}

fn write_if_changed(path: &PathBuf, content: &str) -> Result<()> {
    if fs::read_to_string(path).ok().as_deref() == Some(content) {
        return Ok(());
    }
    fs::write(path, content)?;
    Ok(())
}

fn run_systemctl(args: &[&str]) -> Result<String> {
    let out = Command::new("systemctl")
        .arg("--user")
        .args(args)
        .stdin(Stdio::null())
        .output()?;
    if !out.status.success() {
        let err = String::from_utf8_lossy(&out.stderr);
        bail!("{}", err.trim());
    }
    Ok(String::from_utf8_lossy(&out.stdout).into_owned())
}

/// Inspect all configured schedules alongside live `systemctl --user list-timers` state.
pub fn list_timer_statuses(cfg: &Config) -> Vec<TimerStatus> {
    let live_map = query_live_timers();
    let dir = paths::systemd_user_dir();
    let mut out = Vec::new();

    for plan in &cfg.plans {
        let base = plan_unit_base(&plan.id);
        let unit = format!("{base}.timer");
        let cal = plan.schedule.to_on_calendar().unwrap_or_default();
        let live = live_map.get(&unit);
        let next_run = live
            .map(|l| l.next.clone())
            .filter(|s| !s.is_empty())
            .or_else(|| {
                if !cal.is_empty() {
                    validate_calendar(&cal).ok().map(|(_, n)| n)
                } else {
                    None
                }
            })
            .unwrap_or_default();
        out.push(TimerStatus {
            unit: unit.clone(),
            kind: "plan".into(),
            target_id: plan.id.clone(),
            target_name: plan.name.clone(),
            calendar: cal.clone(),
            summary: plan.schedule.human_summary(),
            enabled: plan.schedule.enabled && !cal.is_empty(),
            active: live.is_some(),
            next_run,
            last_run: live.map(|l| l.last.clone()).unwrap_or_default(),
            persistent: plan.schedule.persistent,
            timer_file: dir.join(&unit).to_string_lossy().into_owned(),
            service_file: dir.join(format!("{base}.service")).to_string_lossy().into_owned(),
        });
    }

    for bp in &cfg.btrfs_plans {
        let base = btrfs_unit_base(&bp.id);
        let unit = format!("{base}.timer");
        let cal = bp.schedule.to_on_calendar().unwrap_or_default();
        let live = live_map.get(&unit);
        let next_run = live
            .map(|l| l.next.clone())
            .filter(|s| !s.is_empty())
            .or_else(|| {
                if !cal.is_empty() {
                    validate_calendar(&cal).ok().map(|(_, n)| n)
                } else {
                    None
                }
            })
            .unwrap_or_default();
        out.push(TimerStatus {
            unit: unit.clone(),
            kind: "btrfs".into(),
            target_id: bp.id.clone(),
            target_name: format!("{} (Btrfs)", bp.name),
            calendar: cal.clone(),
            summary: bp.schedule.human_summary(),
            enabled: bp.schedule.enabled && !cal.is_empty(),
            active: live.is_some(),
            next_run,
            last_run: live.map(|l| l.last.clone()).unwrap_or_default(),
            persistent: bp.schedule.persistent,
            timer_file: dir.join(&unit).to_string_lossy().into_owned(),
            service_file: dir.join(format!("{base}.service")).to_string_lossy().into_owned(),
        });
    }

    for repo in &cfg.repos {
        if repo.prune_policy.enabled {
            let base = prune_unit_base(&repo.id);
            let unit = format!("{base}.timer");
            let cal = repo.prune_policy.calendar.clone();
            let live = live_map.get(&unit);
            out.push(TimerStatus {
                unit: unit.clone(),
                kind: "prune".into(),
                target_id: repo.id.clone(),
                target_name: format!("{} (Prune)", repo.name),
                calendar: cal.clone(),
                summary: format!("Prune ({})", cal),
                enabled: true,
                active: live.is_some(),
                next_run: live
                    .map(|l| l.next.clone())
                    .filter(|s| !s.is_empty())
                    .or_else(|| validate_calendar(&cal).ok().map(|(_, n)| n))
                    .unwrap_or_default(),
                last_run: live.map(|l| l.last.clone()).unwrap_or_default(),
                persistent: true,
                timer_file: dir.join(&unit).to_string_lossy().into_owned(),
                service_file: dir.join(format!("{base}.service")).to_string_lossy().into_owned(),
            });
        }
        if repo.check_policy.enabled {
            let base = check_unit_base(&repo.id);
            let unit = format!("{base}.timer");
            let cal = repo.check_policy.calendar.clone();
            let live = live_map.get(&unit);
            out.push(TimerStatus {
                unit: unit.clone(),
                kind: "check".into(),
                target_id: repo.id.clone(),
                target_name: format!("{} (Check)", repo.name),
                calendar: cal.clone(),
                summary: format!("Check ({})", cal),
                enabled: true,
                active: live.is_some(),
                next_run: live
                    .map(|l| l.next.clone())
                    .filter(|s| !s.is_empty())
                    .or_else(|| validate_calendar(&cal).ok().map(|(_, n)| n))
                    .unwrap_or_default(),
                last_run: live.map(|l| l.last.clone()).unwrap_or_default(),
                persistent: true,
                timer_file: dir.join(&unit).to_string_lossy().into_owned(),
                service_file: dir.join(format!("{base}.service")).to_string_lossy().into_owned(),
            });
        }
    }
    out
}

struct LiveTimerInfo {
    next: String,
    last: String,
}

fn query_live_timers() -> BTreeMap<String, LiveTimerInfo> {
    let mut map = BTreeMap::new();
    if systemctl_disabled() {
        return map;
    }
    let Ok(out) = run_systemctl(&["list-timers", "--all", "--output=json", "cairn-*.timer"]) else {
        return map;
    };
    let Ok(Value::Array(items)) = serde_json::from_str::<Value>(&out) else {
        return map;
    };
    for item in items {
        let Some(unit) = item.get("unit").and_then(|v| v.as_str()) else {
            continue;
        };
        let next = format_usec(item.get("next").and_then(|v| v.as_u64()));
        let last = format_usec(item.get("last").and_then(|v| v.as_u64()));
        map.insert(unit.to_string(), LiveTimerInfo { next, last });
    }
    map
}

fn format_usec(us: Option<u64>) -> String {
    let Some(us) = us.filter(|&v| v > 0) else {
        return String::new();
    };
    let secs = (us / 1_000_000) as i64;
    chrono::DateTime::from_timestamp(secs, 0)
        .map(|dt| {
            dt.with_timezone(&chrono::Local)
                .format("%Y-%m-%d %H:%M")
                .to_string()
        })
        .unwrap_or_default()
}
