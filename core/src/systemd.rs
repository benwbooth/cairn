//! Native cross-platform OS timer management for scheduled backups,
//! repository prunes, integrity checks, and (on Linux) Btrfs snapshots:
//!
//! - **Linux**: `systemd --user` timers (`~/.config/systemd/user/cairn-*.{service,timer}`)
//! - **macOS**: LaunchAgents (`~/Library/LaunchAgents/io.github.benwbooth.cairn.*.plist` via `launchctl`)
//! - **Windows**: Windows Task Scheduler (`\Cairn\cairn-*` via `schtasks.exe` + Task Scheduler XML)
//!
//! Zero background daemon — the OS scheduler invokes `cairn run --scheduled <id>`
//! directly even when the Cairn window is closed.

use crate::config::{BtrfsPlan, Config, Plan, Repo, Schedule};
use crate::paths;
use anyhow::{bail, Result};
use chrono::{Datelike, Duration, Local, NaiveTime, TimeZone, Timelike};
use serde::{Deserialize, Serialize};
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

/// Platform-independent parsed schedule trigger (used for macOS LaunchAgents,
/// Windows Task Scheduler XML, and cross-platform next-run calculation).
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ParsedTrigger {
    Hourly { minute: u32 },
    IntervalHours { hours: u32 },
    Daily { hour: u32, minute: u32 },
    /// `weekday`: 0 = Sun, 1 = Mon, ..., 6 = Sat
    Weekly { weekday: u32, hour: u32, minute: u32 },
    /// `day`: 1..=28
    Monthly { day: u32, hour: u32, minute: u32 },
}

fn scheduler_disabled() -> bool {
    std::env::var_os("CAIRN_NO_SYSTEMCTL").is_some()
        || std::env::var_os("CAIRN_SYSTEMD_DIR").is_some()
        || std::env::var("DBUS_SESSION_BUS_ADDRESS")
            .map(|v| v == "disabled:")
            .unwrap_or(false)
}

/// Resolve the executable path to embed in generated native timers.
/// Prefers a bundled zero-Qt `cairn-cli` binary next to `cairn` when present.
pub fn cairn_bin_path() -> String {
    if let Ok(p) = std::env::var("CAIRN_BIN") {
        if !p.trim().is_empty() {
            return p;
        }
    }
    if let Some(cli) = paths::find_bundled_tool("cairn-cli") {
        return cli.to_string_lossy().into_owned();
    }
    if let Ok(exe) = std::env::current_exe() {
        return exe.to_string_lossy().into_owned();
    }
    "cairn".into()
}

fn current_path_env() -> String {
    std::env::var("PATH").unwrap_or_else(|_| {
        #[cfg(target_os = "macos")]
        {
            "/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin".into()
        }
        #[cfg(not(target_os = "macos"))]
        {
            "/run/current-system/sw/bin:/usr/local/bin:/usr/bin:/bin".into()
        }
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

pub fn launchd_label(base: &str) -> String {
    format!("io.github.benwbooth.{base}")
}

pub fn windows_task_name(base: &str) -> String {
    format!("\\Cairn\\{base}")
}

// ============================================================================
// Schedule parsing & cross-platform next-run calculation
// ============================================================================

fn parse_weekday_num(s: &str) -> Option<u32> {
    let low = s.trim().to_ascii_lowercase();
    if low.starts_with("sun") {
        Some(0)
    } else if low.starts_with("mon") {
        Some(1)
    } else if low.starts_with("tue") {
        Some(2)
    } else if low.starts_with("wed") {
        Some(3)
    } else if low.starts_with("thu") {
        Some(4)
    } else if low.starts_with("fri") {
        Some(5)
    } else if low.starts_with("sat") {
        Some(6)
    } else {
        None
    }
}

fn parse_hhmm_tuple(s: &str) -> (u32, u32) {
    let mut parts = s.trim().split(':');
    let h = parts
        .next()
        .and_then(|v| v.parse::<u32>().ok())
        .unwrap_or(2)
        .min(23);
    let m = parts
        .next()
        .and_then(|v| v.parse::<u32>().ok())
        .unwrap_or(0)
        .min(59);
    (h, m)
}

pub fn parse_schedule(sched: &Schedule) -> Option<ParsedTrigger> {
    if !sched.enabled || sched.preset == "manual" {
        return None;
    }
    let (hour, minute) = parse_hhmm_tuple(&sched.time);
    match sched.preset.as_str() {
        "hourly" => Some(ParsedTrigger::Hourly { minute: 0 }),
        "daily" => Some(ParsedTrigger::Daily { hour, minute }),
        "weekly" => Some(ParsedTrigger::Weekly {
            weekday: parse_weekday_num(&sched.weekday).unwrap_or(0),
            hour,
            minute,
        }),
        "monthly" => Some(ParsedTrigger::Monthly {
            day: sched.day_of_month.clamp(1, 28),
            hour,
            minute,
        }),
        "interval" => {
            let h = sched.interval_hours.clamp(1, 24);
            if h == 1 {
                Some(ParsedTrigger::Hourly { minute: 0 })
            } else {
                Some(ParsedTrigger::IntervalHours { hours: h })
            }
        }
        "calendar" => {
            let cal = sched.on_calendar.trim();
            if cal.is_empty() {
                None
            } else {
                Some(parse_calendar_expr(cal))
            }
        }
        _ => None,
    }
}

/// Parse common systemd `OnCalendar=` strings (e.g. `"hourly"`, `"daily"`,
/// `"Sun *-*-* 03:30:00"`, `"*-*-01 04:00:00"`, `"*-*-* 00/4:00:00"`,
/// `"*-*-* 02:00:00"`) into a portable `ParsedTrigger`.
pub fn parse_calendar_expr(expr: &str) -> ParsedTrigger {
    let trimmed = expr.trim();
    let low = trimmed.to_ascii_lowercase();
    match low.as_str() {
        "hourly" => return ParsedTrigger::Hourly { minute: 0 },
        "daily" => return ParsedTrigger::Daily { hour: 0, minute: 0 },
        "weekly" => {
            return ParsedTrigger::Weekly {
                weekday: 1,
                hour: 0,
                minute: 0,
            }
        }
        "monthly" => {
            return ParsedTrigger::Monthly {
                day: 1,
                hour: 0,
                minute: 0,
            }
        }
        _ => {}
    }

    let tokens: Vec<&str> = trimmed.split_whitespace().collect();
    if tokens.is_empty() {
        return ParsedTrigger::Daily { hour: 3, minute: 0 };
    }

    let mut weekday: Option<u32> = None;
    let mut date_tok: Option<&str> = None;
    let mut time_tok: Option<&str> = None;

    for tok in tokens {
        if weekday.is_none() {
            if let Some(w) = parse_weekday_num(tok) {
                weekday = Some(w);
                continue;
            }
        }
        if tok.contains(':') {
            time_tok = Some(tok);
        } else if tok.contains('-') {
            date_tok = Some(tok);
        }
    }

    if let Some(tt) = time_tok {
        // Check for interval syntax like `00/4:00:00` or `*/4:00:00`
        if let Some((h_part, _)) = tt.split_once(':') {
            if let Some((_, step_s)) = h_part.split_once('/') {
                if let Ok(hours) = step_s.parse::<u32>() {
                    let h = hours.clamp(1, 24);
                    return if h == 1 {
                        ParsedTrigger::Hourly { minute: 0 }
                    } else {
                        ParsedTrigger::IntervalHours { hours: h }
                    };
                }
            }
        }
    }

    let (hour, minute) = time_tok.map(parse_hhmm_tuple).unwrap_or((3, 0));

    if let Some(w) = weekday {
        return ParsedTrigger::Weekly {
            weekday: w,
            hour,
            minute,
        };
    }

    if let Some(dt) = date_tok {
        if let Some(day_s) = dt.rsplit('-').next() {
            if let Ok(day) = day_s.parse::<u32>() {
                return ParsedTrigger::Monthly {
                    day: day.clamp(1, 28),
                    hour,
                    minute,
                };
            }
        }
    }

    ParsedTrigger::Daily { hour, minute }
}

/// Compute the next local wall-clock occurrence for `trigger` (used on macOS &
/// Windows where `systemd-analyze` is not present).
pub fn compute_next_run(trigger: &ParsedTrigger) -> String {
    let now = Local::now();
    let next = match *trigger {
        ParsedTrigger::Hourly { minute } => {
            let mut candidate = now
                .date_naive()
                .and_hms_opt(now.hour(), minute.min(59), 0)
                .and_then(|ndt| Local.from_local_datetime(&ndt).single())
                .unwrap_or(now);
            if candidate <= now {
                candidate += Duration::hours(1);
            }
            candidate
        }
        ParsedTrigger::IntervalHours { hours } => {
            let step = hours.clamp(1, 24) as i64;
            let next_h = ((now.hour() as i64) / step + 1) * step;
            let day_start = now
                .date_naive()
                .and_time(NaiveTime::from_hms_opt(0, 0, 0).unwrap());
            let target = day_start + Duration::hours(next_h);
            Local
                .from_local_datetime(&target)
                .single()
                .unwrap_or(now + Duration::hours(step))
        }
        ParsedTrigger::Daily { hour, minute } => {
            let t = NaiveTime::from_hms_opt(hour.min(23), minute.min(59), 0).unwrap();
            let mut ndt = now.date_naive().and_time(t);
            if ndt <= now.naive_local() {
                ndt += Duration::days(1);
            }
            Local.from_local_datetime(&ndt).single().unwrap_or(now)
        }
        ParsedTrigger::Weekly {
            weekday,
            hour,
            minute,
        } => {
            let t = NaiveTime::from_hms_opt(hour.min(23), minute.min(59), 0).unwrap();
            let cur_w = now.weekday().num_days_from_sunday();
            let mut delta = (weekday as i64 - cur_w as i64).rem_euclid(7);
            let mut ndt = (now.date_naive() + Duration::days(delta)).and_time(t);
            if ndt <= now.naive_local() {
                delta += 7;
                ndt = (now.date_naive() + Duration::days(delta)).and_time(t);
            }
            Local.from_local_datetime(&ndt).single().unwrap_or(now)
        }
        ParsedTrigger::Monthly { day, hour, minute } => {
            let t = NaiveTime::from_hms_opt(hour.min(23), minute.min(59), 0).unwrap();
            let d = day.clamp(1, 28);
            let cur = now.date_naive();
            let this_month = cur.with_day(d).unwrap_or(cur).and_time(t);
            let ndt = if this_month > now.naive_local() {
                this_month
            } else {
                let (ny, nm) = if cur.month() == 12 {
                    (cur.year() + 1, 1)
                } else {
                    (cur.year(), cur.month() + 1)
                };
                chrono::NaiveDate::from_ymd_opt(ny, nm, d)
                    .unwrap_or(cur + Duration::days(30))
                    .and_time(t)
            };
            Local.from_local_datetime(&ndt).single().unwrap_or(now)
        }
    };
    next.format("%Y-%m-%d %H:%M").to_string()
}

// ============================================================================
// Linux systemd --user renderers
// ============================================================================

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
        persistent = if plan.schedule.persistent {
            "true"
        } else {
            "false"
        },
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
        persistent = if plan.schedule.persistent {
            "true"
        } else {
            "false"
        },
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

// ============================================================================
// macOS LaunchAgent (.plist) renderer
// ============================================================================

fn xml_escape(s: &str) -> String {
    s.replace('&', "&amp;")
        .replace('<', "&lt;")
        .replace('>', "&gt;")
        .replace('"', "&quot;")
        .replace('\'', "&apos;")
}

pub fn render_launchd_plist(
    label: &str,
    bin: &str,
    args: &[&str],
    trigger: &ParsedTrigger,
    log_path: &str,
) -> String {
    let mut prog_args = format!("    <string>{}</string>\n", xml_escape(bin));
    for a in args {
        prog_args.push_str(&format!("    <string>{}</string>\n", xml_escape(a)));
    }

    let schedule_block = match *trigger {
        ParsedTrigger::Hourly { minute } => format!(
            "  <key>StartCalendarInterval</key>\n  <dict>\n    <key>Minute</key>\n    <integer>{minute}</integer>\n  </dict>\n"
        ),
        ParsedTrigger::IntervalHours { hours } => {
            let secs = (hours.clamp(1, 24) as u64) * 3600;
            format!("  <key>StartInterval</key>\n  <integer>{secs}</integer>\n")
        }
        ParsedTrigger::Daily { hour, minute } => format!(
            "  <key>StartCalendarInterval</key>\n  <dict>\n    <key>Hour</key>\n    <integer>{hour}</integer>\n    <key>Minute</key>\n    <integer>{minute}</integer>\n  </dict>\n"
        ),
        ParsedTrigger::Weekly {
            weekday,
            hour,
            minute,
        } => format!(
            "  <key>StartCalendarInterval</key>\n  <dict>\n    <key>Weekday</key>\n    <integer>{weekday}</integer>\n    <key>Hour</key>\n    <integer>{hour}</integer>\n    <key>Minute</key>\n    <integer>{minute}</integer>\n  </dict>\n"
        ),
        ParsedTrigger::Monthly { day, hour, minute } => format!(
            "  <key>StartCalendarInterval</key>\n  <dict>\n    <key>Day</key>\n    <integer>{day}</integer>\n    <key>Hour</key>\n    <integer>{hour}</integer>\n    <key>Minute</key>\n    <integer>{minute}</integer>\n  </dict>\n"
        ),
    };

    let mut path_env = current_path_env();
    for extra in ["/opt/homebrew/bin", "/usr/local/bin"] {
        if !path_env.split(':').any(|p| p == extra) {
            path_env = format!("{extra}:{path_env}");
        }
    }

    format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n\
         <!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n\
         <plist version=\"1.0\">\n\
         <dict>\n\
           <key>Label</key>\n\
           <string>{label}</string>\n\
           <key>ProgramArguments</key>\n\
           <array>\n\
         {prog_args}\
           </array>\n\
         {schedule_block}\
           <key>EnvironmentVariables</key>\n\
           <dict>\n\
             <key>PATH</key>\n\
             <string>{path_env}</string>\n\
           </dict>\n\
           <key>ProcessType</key>\n\
           <string>Background</string>\n\
           <key>LowPriorityIO</key>\n\
           <true/>\n\
           <key>StandardOutPath</key>\n\
           <string>{log}</string>\n\
           <key>StandardErrorPath</key>\n\
           <string>{log}</string>\n\
         </dict>\n\
         </plist>\n",
        label = xml_escape(label),
        path_env = xml_escape(&path_env),
        log = xml_escape(log_path),
    )
}

// ============================================================================
// Windows Task Scheduler XML renderer
// ============================================================================

pub fn render_windows_task_xml(
    description: &str,
    bin: &str,
    args: &[&str],
    trigger: &ParsedTrigger,
    persistent: bool,
) -> String {
    let trigger_xml = match *trigger {
        ParsedTrigger::Hourly { minute } => format!(
            "    <CalendarTrigger>\n\
                   <Repetition>\n\
                     <Interval>PT1H</Interval>\n\
                     <StopAtDurationEnd>false</StopAtDurationEnd>\n\
                   </Repetition>\n\
                   <StartBoundary>2025-01-01T00:{minute:02}:00</StartBoundary>\n\
                   <Enabled>true</Enabled>\n\
                   <ScheduleByDay>\n\
                     <DaysInterval>1</DaysInterval>\n\
                   </ScheduleByDay>\n\
                 </CalendarTrigger>"
        ),
        ParsedTrigger::IntervalHours { hours } => {
            let h = hours.clamp(1, 24);
            format!(
                "    <CalendarTrigger>\n\
                       <Repetition>\n\
                         <Interval>PT{h}H</Interval>\n\
                         <StopAtDurationEnd>false</StopAtDurationEnd>\n\
                       </Repetition>\n\
                       <StartBoundary>2025-01-01T00:00:00</StartBoundary>\n\
                       <Enabled>true</Enabled>\n\
                       <ScheduleByDay>\n\
                         <DaysInterval>1</DaysInterval>\n\
                       </ScheduleByDay>\n\
                     </CalendarTrigger>"
            )
        }
        ParsedTrigger::Daily { hour, minute } => format!(
            "    <CalendarTrigger>\n\
                   <StartBoundary>2025-01-01T{hour:02}:{minute:02}:00</StartBoundary>\n\
                   <Enabled>true</Enabled>\n\
                   <ScheduleByDay>\n\
                     <DaysInterval>1</DaysInterval>\n\
                   </ScheduleByDay>\n\
                 </CalendarTrigger>"
        ),
        ParsedTrigger::Weekly {
            weekday,
            hour,
            minute,
        } => {
            let day_tag = match weekday {
                0 => "Sunday",
                1 => "Monday",
                2 => "Tuesday",
                3 => "Wednesday",
                4 => "Thursday",
                5 => "Friday",
                _ => "Saturday",
            };
            format!(
                "    <CalendarTrigger>\n\
                       <StartBoundary>2025-01-01T{hour:02}:{minute:02}:00</StartBoundary>\n\
                       <Enabled>true</Enabled>\n\
                       <ScheduleByWeek>\n\
                         <DaysOfWeek><{day_tag} /></DaysOfWeek>\n\
                         <WeeksInterval>1</WeeksInterval>\n\
                       </ScheduleByWeek>\n\
                     </CalendarTrigger>"
            )
        }
        ParsedTrigger::Monthly { day, hour, minute } => {
            let d = day.clamp(1, 28);
            format!(
                "    <CalendarTrigger>\n\
                       <StartBoundary>2025-01-{d:02}T{hour:02}:{minute:02}:00</StartBoundary>\n\
                       <Enabled>true</Enabled>\n\
                       <ScheduleByMonth>\n\
                         <DaysOfMonth><Day>{d}</Day></DaysOfMonth>\n\
                         <Months>\n\
                           <January /><February /><March /><April /><May /><June />\n\
                           <July /><August /><September /><October /><November /><December />\n\
                         </Months>\n\
                       </ScheduleByMonth>\n\
                     </CalendarTrigger>"
            )
        }
    };

    let arg_str = args
        .iter()
        .map(|a| {
            if a.contains(' ') {
                format!("\"{}\"", a.replace('"', "\\\""))
            } else {
                (*a).to_string()
            }
        })
        .collect::<Vec<_>>()
        .join(" ");

    format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n\
         <Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">\n\
           <RegistrationInfo>\n\
             <Description>{desc}</Description>\n\
           </RegistrationInfo>\n\
           <Triggers>\n\
         {trigger_xml}\n\
           </Triggers>\n\
           <Settings>\n\
             <MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>\n\
             <DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>\n\
             <StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>\n\
             <StartWhenAvailable>{persistent}</StartWhenAvailable>\n\
             <RunOnlyIfNetworkAvailable>false</RunOnlyIfNetworkAvailable>\n\
             <Enabled>true</Enabled>\n\
             <Hidden>true</Hidden>\n\
           </Settings>\n\
           <Actions Context=\"Author\">\n\
             <Exec>\n\
               <Command>{cmd}</Command>\n\
               <Arguments>{args}</Arguments>\n\
             </Exec>\n\
           </Actions>\n\
         </Task>\n",
        desc = xml_escape(&sanitize_desc(description)),
        persistent = if persistent { "true" } else { "false" },
        cmd = xml_escape(bin),
        args = xml_escape(&arg_str),
    )
}

// ============================================================================
// Common helpers
// ============================================================================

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

fn write_if_changed(path: &PathBuf, content: &str) -> Result<bool> {
    if fs::read_to_string(path).ok().as_deref() == Some(content) {
        return Ok(false);
    }
    fs::write(path, content)?;
    Ok(true)
}

#[cfg(target_os = "windows")]
fn run_schtasks(args: &[&str]) -> Result<String> {
    use std::os::windows::process::CommandExt;
    let out = Command::new("schtasks")
        .args(args)
        .creation_flags(0x0800_0000) // CREATE_NO_WINDOW
        .stdin(Stdio::null())
        .output()?;
    if !out.status.success() {
        let err = String::from_utf8_lossy(&out.stderr);
        let msg = if err.trim().is_empty() {
            String::from_utf8_lossy(&out.stdout).trim().to_string()
        } else {
            err.trim().to_string()
        };
        bail!("{msg}");
    }
    Ok(String::from_utf8_lossy(&out.stdout).into_owned())
}

#[cfg(target_os = "macos")]
fn launchctl_domain() -> String {
    let uid = unsafe { libc::geteuid() };
    format!("gui/{uid}")
}

#[cfg(target_os = "macos")]
fn run_launchctl(args: &[&str]) -> Result<String> {
    let out = Command::new("launchctl")
        .args(args)
        .stdin(Stdio::null())
        .output()?;
    if !out.status.success() {
        let err = String::from_utf8_lossy(&out.stderr);
        bail!("{}", err.trim());
    }
    Ok(String::from_utf8_lossy(&out.stdout).into_owned())
}

/// Validate a calendar expression (`systemd-analyze calendar` on Linux;
/// portable parser + next-run calculation on macOS & Windows).
pub fn validate_calendar(expr: &str) -> Result<(String, String)> {
    let expr = expr.trim();
    if expr.is_empty() {
        bail!("Calendar expression cannot be empty.");
    }
    #[cfg(target_os = "linux")]
    {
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
                return Ok((norm, next));
            }
            Ok(o) => {
                let err = String::from_utf8_lossy(&o.stderr);
                let msg = err
                    .lines()
                    .next()
                    .unwrap_or("Invalid systemd calendar expression");
                bail!("{}", msg.trim())
            }
            Err(_) => {}
        }
    }
    let trig = parse_calendar_expr(expr);
    Ok((expr.to_string(), compute_next_run(&trig)))
}

// ============================================================================
// Sync native OS timers
// ============================================================================

#[cfg(any(target_os = "macos", target_os = "windows"))]
struct DesiredJob {
    base: String,
    description: String,
    args: Vec<String>,
    trigger: ParsedTrigger,
    persistent: bool,
}

#[cfg(any(target_os = "macos", target_os = "windows"))]
fn collect_desired_jobs(cfg: &Config) -> Vec<DesiredJob> {
    let mut jobs = Vec::new();
    for plan in &cfg.plans {
        if let Some(trigger) = parse_schedule(&plan.schedule) {
            jobs.push(DesiredJob {
                base: plan_unit_base(&plan.id),
                description: format!("Cairn backup plan: {}", plan.name),
                args: vec!["run".into(), "--scheduled".into(), plan.id.clone()],
                trigger,
                persistent: plan.schedule.persistent,
            });
        }
    }
    for repo in &cfg.repos {
        if repo.prune_policy.enabled && !repo.prune_policy.calendar.trim().is_empty() {
            jobs.push(DesiredJob {
                base: prune_unit_base(&repo.id),
                description: format!("Cairn repository prune: {}", repo.name),
                args: vec!["prune".into(), "--scheduled".into(), repo.id.clone()],
                trigger: parse_calendar_expr(repo.prune_policy.calendar.trim()),
                persistent: true,
            });
        }
        if repo.check_policy.enabled && !repo.check_policy.calendar.trim().is_empty() {
            jobs.push(DesiredJob {
                base: check_unit_base(&repo.id),
                description: format!("Cairn repository check: {}", repo.name),
                args: vec!["check".into(), "--scheduled".into(), repo.id.clone()],
                trigger: parse_calendar_expr(repo.check_policy.calendar.trim()),
                persistent: true,
            });
        }
    }
    jobs
}

/// Synchronize native OS timers (`systemd --user` on Linux, `launchd`
/// LaunchAgents on macOS, Windows Task Scheduler on Windows) to match `cfg`.
pub fn sync_timers(cfg: &Config) -> Result<SyncReport> {
    #[cfg(target_os = "macos")]
    {
        sync_timers_macos(cfg)
    }
    #[cfg(target_os = "windows")]
    {
        sync_timers_windows(cfg)
    }
    #[cfg(not(any(target_os = "macos", target_os = "windows")))]
    {
        sync_timers_linux(cfg)
    }
}

#[cfg(target_os = "macos")]
fn sync_timers_macos(cfg: &Config) -> Result<SyncReport> {
    let dir = paths::systemd_user_dir();
    fs::create_dir_all(&dir)?;
    let log_dir = paths::home_dir().join("Library/Logs/Cairn");
    let _ = fs::create_dir_all(&log_dir);
    let bin = cairn_bin_path();

    let jobs = collect_desired_jobs(cfg);
    let mut desired: BTreeMap<String, String> = BTreeMap::new();
    for job in &jobs {
        let label = launchd_label(&job.base);
        let arg_refs: Vec<&str> = job.args.iter().map(|s| s.as_str()).collect();
        let log_path = log_dir.join(format!("{}.log", job.base));
        let plist = render_launchd_plist(
            &label,
            &bin,
            &arg_refs,
            &job.trigger,
            &log_path.to_string_lossy(),
        );
        desired.insert(label, plist);
    }

    let mut existing: BTreeSet<String> = BTreeSet::new();
    if let Ok(rd) = fs::read_dir(&dir) {
        for e in rd.flatten() {
            let name = e.file_name().to_string_lossy().into_owned();
            if name.starts_with("io.github.benwbooth.cairn-") && name.ends_with(".plist") {
                if let Some(label) = name.strip_suffix(".plist") {
                    existing.insert(label.to_string());
                }
            }
        }
    }

    let active_ctl = !scheduler_disabled();
    let domain = launchctl_domain();
    let mut report = SyncReport {
        enabled: Vec::new(),
        removed: Vec::new(),
        systemctl_used: active_ctl,
        warnings: Vec::new(),
    };

    for old in existing {
        if !desired.contains_key(&old) {
            let plist_path = dir.join(format!("{old}.plist"));
            if active_ctl {
                let target = format!("{domain}/{old}");
                let _ = run_launchctl(&["bootout", &target]);
            }
            let _ = fs::remove_file(&plist_path);
            report.removed.push(format!("{old}.plist"));
        }
    }

    for (label, plist) in &desired {
        let plist_path = dir.join(format!("{label}.plist"));
        let changed = write_if_changed(&plist_path, plist)?;
        if active_ctl {
            let p_str = plist_path.to_string_lossy().into_owned();
            let target = format!("{domain}/{label}");
            let already_loaded = run_launchctl(&["print", &target]).is_ok();
            if changed && already_loaded {
                let _ = run_launchctl(&["bootout", &target]);
            }
            if changed || !already_loaded {
                if let Err(e) = run_launchctl(&["bootstrap", &domain, &p_str]) {
                    report
                        .warnings
                        .push(format!("launchctl bootstrap {label}: {e}"));
                }
            }
        }
        report.enabled.push(format!("{label}.plist"));
    }

    Ok(report)
}

#[cfg(target_os = "windows")]
fn sync_timers_windows(cfg: &Config) -> Result<SyncReport> {
    let dir = paths::systemd_user_dir();
    fs::create_dir_all(&dir)?;
    let bin = cairn_bin_path();

    let jobs = collect_desired_jobs(cfg);
    let mut desired: BTreeMap<String, String> = BTreeMap::new();
    for job in &jobs {
        let arg_refs: Vec<&str> = job.args.iter().map(|s| s.as_str()).collect();
        let xml = render_windows_task_xml(
            &job.description,
            &bin,
            &arg_refs,
            &job.trigger,
            job.persistent,
        );
        desired.insert(job.base.clone(), xml);
    }

    let mut existing: BTreeSet<String> = BTreeSet::new();
    if let Ok(rd) = fs::read_dir(&dir) {
        for e in rd.flatten() {
            let name = e.file_name().to_string_lossy().into_owned();
            if name.starts_with("cairn-") && name.ends_with(".xml") {
                if let Some(base) = name.strip_suffix(".xml") {
                    existing.insert(base.to_string());
                }
            }
        }
    }

    let active_ctl = !scheduler_disabled();
    if active_ctl {
        for base in query_windows_live_tasks().keys() {
            existing.insert(base.clone());
        }
    }

    let mut report = SyncReport {
        enabled: Vec::new(),
        removed: Vec::new(),
        systemctl_used: active_ctl,
        warnings: Vec::new(),
    };

    for old in existing {
        if !desired.contains_key(&old) {
            let tn = windows_task_name(&old);
            if active_ctl {
                let _ = run_schtasks(&["/Delete", "/F", "/TN", &tn]);
            }
            let _ = fs::remove_file(dir.join(format!("{old}.xml")));
            report.removed.push(tn);
        }
    }

    for (base, xml) in &desired {
        let xml_path = dir.join(format!("{base}.xml"));
        write_if_changed(&xml_path, xml)?;
        let tn = windows_task_name(base);
        if active_ctl {
            let xml_s = xml_path.to_string_lossy().into_owned();
            if let Err(e) = run_schtasks(&["/Create", "/F", "/TN", &tn, "/XML", &xml_s]) {
                report.warnings.push(format!("schtasks {tn}: {e}"));
            }
        }
        report.enabled.push(tn);
    }

    Ok(report)
}

#[cfg(not(any(target_os = "macos", target_os = "windows")))]
fn sync_timers_linux(cfg: &Config) -> Result<SyncReport> {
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
                if let Some(base) = name
                    .strip_suffix(".timer")
                    .or_else(|| name.strip_suffix(".service"))
                {
                    existing_bases.insert(base.to_string());
                }
            }
        }
    }

    let mut report = SyncReport {
        enabled: Vec::new(),
        removed: Vec::new(),
        systemctl_used: !scheduler_disabled(),
        warnings: Vec::new(),
    };

    // Disable and remove obsolete units
    for old in existing_bases {
        if !desired.contains_key(&old) {
            let timer_name = format!("{old}.timer");
            if report.systemctl_used {
                let _ = user_systemd(|m| { let _ = m.call_method("StopUnit", &(timer_name.as_str(), "replace")); m.call_method("DisableUnitFiles", &(vec![timer_name.as_str()], false)).map(|_| ()) });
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
        if let Err(e) = user_systemd(|m| m.call_method("Reload", &()).map(|_| ())) {
            report.warnings.push(format!("systemctl daemon-reload: {e}"));
        } else {
            for base in desired.keys() {
                let timer_name = format!("{base}.timer");
                if let Err(e) = user_systemd(|m| {
                    m.call_method("EnableUnitFiles", &(vec![timer_name.as_str()], false, true))?;
                    m.call_method("Reload", &())?;
                    m.call_method("StartUnit", &(timer_name.as_str(), "replace")).map(|_| ())
                }) {
                    report.warnings.push(format!("enable {timer_name}: {e}"));
                }
            }
        }
    }

    Ok(report)
}

/// The user's systemd manager over D-Bus (no systemctl): runs `f` with it.
#[cfg(not(any(target_os = "macos", target_os = "windows")))]
fn user_systemd(f: impl FnOnce(&zbus::blocking::Proxy) -> zbus::Result<()>) -> Result<()> {
    let c = zbus::blocking::Connection::session()?;
    let m = zbus::blocking::Proxy::new(&c, "org.freedesktop.systemd1", "/org/freedesktop/systemd1", "org.freedesktop.systemd1.Manager")?;
    f(&m).map_err(|e| anyhow::anyhow!("{e}"))
}

// ============================================================================
// Live timer status inspection
// ============================================================================

struct LiveTimerInfo {
    next: String,
    last: String,
}

fn unit_display_and_paths(dir: &std::path::Path, base: &str) -> (String, String, String) {
    #[cfg(target_os = "macos")]
    {
        let label = launchd_label(base);
        let plist = dir.join(format!("{label}.plist"));
        (label, plist.to_string_lossy().into_owned(), String::new())
    }
    #[cfg(target_os = "windows")]
    {
        let tn = windows_task_name(base);
        let xml = dir.join(format!("{base}.xml"));
        (tn, xml.to_string_lossy().into_owned(), String::new())
    }
    #[cfg(not(any(target_os = "macos", target_os = "windows")))]
    {
        let unit = format!("{base}.timer");
        (
            unit.clone(),
            dir.join(&unit).to_string_lossy().into_owned(),
            dir.join(format!("{base}.service"))
                .to_string_lossy()
                .into_owned(),
        )
    }
}

/// Inspect all configured schedules alongside live OS scheduler state.
pub fn list_timer_statuses(cfg: &Config) -> Vec<TimerStatus> {
    let live_map = query_live_timers();
    let dir = paths::systemd_user_dir();
    let mut out = Vec::new();

    for plan in &cfg.plans {
        let base = plan_unit_base(&plan.id);
        let (unit, timer_file, service_file) = unit_display_and_paths(&dir, &base);
        let cal = plan.schedule.to_on_calendar().unwrap_or_default();
        let live = live_map.get(&base);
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
            unit,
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
            timer_file,
            service_file,
        });
    }

    #[cfg(target_os = "linux")]
    for bp in &cfg.btrfs_plans {
        let base = btrfs_unit_base(&bp.id);
        let (unit, timer_file, service_file) = unit_display_and_paths(&dir, &base);
        let cal = bp.schedule.to_on_calendar().unwrap_or_default();
        let live = live_map.get(&base);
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
            unit,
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
            timer_file,
            service_file,
        });
    }

    for repo in &cfg.repos {
        if repo.prune_policy.enabled {
            let base = prune_unit_base(&repo.id);
            let (unit, timer_file, service_file) = unit_display_and_paths(&dir, &base);
            let cal = repo.prune_policy.calendar.clone();
            let live = live_map.get(&base);
            out.push(TimerStatus {
                unit,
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
                timer_file,
                service_file,
            });
        }
        if repo.check_policy.enabled {
            let base = check_unit_base(&repo.id);
            let (unit, timer_file, service_file) = unit_display_and_paths(&dir, &base);
            let cal = repo.check_policy.calendar.clone();
            let live = live_map.get(&base);
            out.push(TimerStatus {
                unit,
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
                timer_file,
                service_file,
            });
        }
    }
    out
}

/// Returns live timers keyed by unit `base` (e.g. `cairn-plan-docs`).
fn query_live_timers() -> BTreeMap<String, LiveTimerInfo> {
    if scheduler_disabled() {
        return BTreeMap::new();
    }
    #[cfg(target_os = "macos")]
    {
        query_macos_live_agents()
    }
    #[cfg(target_os = "windows")]
    {
        query_windows_live_tasks()
    }
    #[cfg(not(any(target_os = "macos", target_os = "windows")))]
    {
        query_linux_live_timers()
    }
}

#[cfg(target_os = "macos")]
fn query_macos_live_agents() -> BTreeMap<String, LiveTimerInfo> {
    let mut map = BTreeMap::new();
    let Ok(out) = run_launchctl(&["list"]) else {
        return map;
    };
    for line in out.lines().skip(1) {
        if let Some(label) = line.split_whitespace().last() {
            if let Some(base) = label.strip_prefix("io.github.benwbooth.") {
                if base.starts_with("cairn-") {
                    map.insert(
                        base.to_string(),
                        LiveTimerInfo {
                            next: String::new(),
                            last: String::new(),
                        },
                    );
                }
            }
        }
    }
    map
}

#[cfg(target_os = "windows")]
fn query_windows_live_tasks() -> BTreeMap<String, LiveTimerInfo> {
    let mut map = BTreeMap::new();
    let Ok(out) = run_schtasks(&["/Query", "/FO", "CSV", "/NH"]) else {
        return map;
    };
    for line in out.lines() {
        let cols = parse_csv_line(line);
        let Some(name) = cols.first() else { continue };
        let Some(base) = name.strip_prefix("\\Cairn\\") else {
            continue;
        };
        if !base.starts_with("cairn-") {
            continue;
        }
        let next = cols
            .get(1)
            .cloned()
            .filter(|s| !s.eq_ignore_ascii_case("N/A"))
            .unwrap_or_default();
        map.insert(
            base.to_string(),
            LiveTimerInfo {
                next,
                last: String::new(),
            },
        );
    }
    map
}

#[cfg(any(target_os = "windows", test))]
fn parse_csv_line(line: &str) -> Vec<String> {
    let mut cols = Vec::new();
    let mut cur = String::new();
    let mut in_quotes = false;
    let mut chars = line.chars().peekable();
    while let Some(c) = chars.next() {
        if c == '"' {
            if in_quotes && chars.peek() == Some(&'"') {
                cur.push('"');
                chars.next();
            } else {
                in_quotes = !in_quotes;
            }
        } else if c == ',' && !in_quotes {
            cols.push(std::mem::take(&mut cur));
        } else {
            cur.push(c);
        }
    }
    cols.push(cur);
    cols
}

#[cfg(not(any(target_os = "macos", target_os = "windows")))]
fn query_linux_live_timers() -> BTreeMap<String, LiveTimerInfo> {
    let mut map = BTreeMap::new();
    // cairn-*.timer units and their next/last runs (Timer properties over
    // D-Bus: what `systemctl list-timers --output=json` gave).
    type Row = (String, String, String, String, String, String, zbus::zvariant::OwnedObjectPath, u32, String, zbus::zvariant::OwnedObjectPath);
    let Ok(c) = zbus::blocking::Connection::session() else { return map };
    let Ok(m) = zbus::blocking::Proxy::new(&c, "org.freedesktop.systemd1", "/org/freedesktop/systemd1", "org.freedesktop.systemd1.Manager") else { return map };
    let rows: Vec<Row> = m.call("ListUnitsByPatterns", &(Vec::<&str>::new(), vec!["cairn-*.timer"])).unwrap_or_default();
    for r in rows {
        let Ok(t) = zbus::blocking::Proxy::new(&c, "org.freedesktop.systemd1", r.6.clone(), "org.freedesktop.systemd1.Timer") else { continue };
        let next = t.get_property::<u64>("NextElapseUSecRealtime").ok();
        let last = t.get_property::<u64>("LastTriggerUSec").ok();
        let base = r.0.strip_suffix(".timer").unwrap_or(&r.0).to_string();
        map.insert(base, LiveTimerInfo { next: format_usec(next), last: format_usec(last) });
    }
    map
}

#[cfg(not(any(target_os = "macos", target_os = "windows")))]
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

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_calendar_expressions_and_renders_native_timers() {
        assert_eq!(
            parse_calendar_expr("Sun *-*-* 03:30:00"),
            ParsedTrigger::Weekly {
                weekday: 0,
                hour: 3,
                minute: 30
            }
        );
        assert_eq!(
            parse_calendar_expr("*-*-01 04:00:00"),
            ParsedTrigger::Monthly {
                day: 1,
                hour: 4,
                minute: 0
            }
        );
        assert_eq!(
            parse_calendar_expr("*-*-* 00/4:00:00"),
            ParsedTrigger::IntervalHours { hours: 4 }
        );
        assert_eq!(
            parse_calendar_expr("*-*-* 02:15:00"),
            ParsedTrigger::Daily {
                hour: 2,
                minute: 15
            }
        );

        let plist = render_launchd_plist(
            "io.github.benwbooth.cairn-plan-docs",
            "/Applications/Cairn.app/Contents/MacOS/cairn",
            &["run", "--scheduled", "docs"],
            &ParsedTrigger::Daily {
                hour: 2,
                minute: 15,
            },
            "/Users/test/Library/Logs/Cairn/cairn-plan-docs.log",
        );
        assert!(plist.contains("<string>io.github.benwbooth.cairn-plan-docs</string>"));
        assert!(plist.contains("<key>StartCalendarInterval</key>"));
        assert!(plist.contains("<integer>15</integer>"));

        let xml = render_windows_task_xml(
            "Cairn backup plan: Docs",
            r"C:\Program Files\Cairn\cairn.exe",
            &["run", "--scheduled", "docs"],
            &ParsedTrigger::Weekly {
                weekday: 0,
                hour: 3,
                minute: 30,
            },
            true,
        );
        assert!(xml.contains("<Sunday />"));
        assert!(xml.contains("<StartWhenAvailable>true</StartWhenAvailable>"));
        assert!(xml.contains("run --scheduled docs"));

        let cols = parse_csv_line(r#""\Cairn\cairn-plan-docs","11/28/2026 2:00:00 AM","Ready""#);
        assert_eq!(cols[0], r"\Cairn\cairn-plan-docs");
        assert_eq!(cols[1], "11/28/2026 2:00:00 AM");
    }
}
