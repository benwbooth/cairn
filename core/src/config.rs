//! Cairn configuration: repositories, backup plans, schedules, retention
//! policies, lifecycle hooks, and app settings.
//!
//! Stored atomically at `~/.config/cairn/config.json`. Secrets (repository
//! passwords) live in the system keyring (secrets.rs), never in config.json.

use crate::paths;
use anyhow::{bail, Context, Result};
use chrono::Utc;
use serde::{Deserialize, Serialize};
use std::collections::BTreeMap;
use std::fs;
use std::path::Path;

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Config {
    pub version: u32,
    pub repos: Vec<Repo>,
    pub plans: Vec<Plan>,
    pub btrfs_plans: Vec<BtrfsPlan>,
    pub settings: Settings,
}

impl Default for Config {
    fn default() -> Self {
        Self {
            version: 1,
            repos: Vec::new(),
            plans: Vec::new(),
            btrfs_plans: Vec::new(),
            settings: Settings::default(),
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct BtrfsPlan {
    pub id: String,
    pub name: String,
    /// Mounted Btrfs subvolume path (e.g. "/home" or "/").
    pub source_subvolume: String,
    /// Destination directory on the same Btrfs filesystem where snapshots are stored.
    pub snapshot_dir: String,
    /// Create read-only snapshots (`btrfs subvolume snapshot -r`).
    pub read_only: bool,
    /// Use `pkexec` when root privileges are needed to create/delete/restore snapshots.
    pub use_pkexec: bool,
    pub schedule: Schedule,
    pub keep_last: u32,
    pub keep_hourly: u32,
    pub keep_daily: u32,
    pub keep_weekly: u32,
    pub keep_monthly: u32,
    pub created_at: String,
}

impl Default for BtrfsPlan {
    fn default() -> Self {
        Self {
            id: String::new(),
            name: String::new(),
            source_subvolume: "/home".into(),
            snapshot_dir: "/home/.snapshots".into(),
            read_only: true,
            use_pkexec: false,
            schedule: Schedule {
                enabled: true,
                preset: "hourly".into(),
                time: "00:00".into(),
                persistent: true,
                randomized_delay_sec: 120,
                ..Default::default()
            },
            keep_last: 5,
            keep_hourly: 24,
            keep_daily: 7,
            keep_weekly: 4,
            keep_monthly: 6,
            created_at: Utc::now().to_rfc3339(),
        }
    }
}

impl BtrfsPlan {
    pub fn normalize(&mut self) {
        self.name = self.name.trim().to_string();
        if self.id.trim().is_empty() {
            self.id = slugify(&self.name);
        } else {
            self.id = slugify(&self.id);
        }
        self.source_subvolume = self.source_subvolume.trim().to_string();
        self.snapshot_dir = self.snapshot_dir.trim().to_string();
        if self.created_at.is_empty() {
            self.created_at = Utc::now().to_rfc3339();
        }
    }

    pub fn retention_summary(&self) -> String {
        let mut parts = Vec::new();
        for (label, n) in [
            ("last", self.keep_last),
            ("hourly", self.keep_hourly),
            ("daily", self.keep_daily),
            ("weekly", self.keep_weekly),
            ("monthly", self.keep_monthly),
        ] {
            if n > 0 {
                parts.push(format!("{n} {label}"));
            }
        }
        if parts.is_empty() {
            "Keep all snapshots".into()
        } else {
            format!("Keep {}", parts.join(", "))
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Settings {
    /// "auto" (follow Hearth), "dark", or "light".
    pub appearance: String,
    /// Optional explicit path to restic binary.
    pub restic_binary: String,
    /// Optional explicit path to rclone binary.
    pub rclone_binary: String,
    /// Send desktop notification on successful scheduled backup.
    pub notify_success: bool,
    /// Send desktop notification on backup failure or warning.
    pub notify_error: bool,
    /// Automatically sync systemd --user timers when config changes.
    pub systemd_auto_sync: bool,
}

impl Default for Settings {
    fn default() -> Self {
        Self {
            appearance: "auto".into(),
            restic_binary: String::new(),
            rclone_binary: String::new(),
            notify_success: false,
            notify_error: true,
            systemd_auto_sync: true,
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Repo {
    pub id: String,
    pub name: String,
    /// "hearth_google" | "rclone" | "local" | "sftp" | "rest" | "s3" | "b2" | "custom"
    pub kind: String,
    /// When kind == "hearth_google", the Hearth Internet Accounts id & email.
    pub hearth_account_id: String,
    pub hearth_email: String,
    /// When kind == "rclone", the rclone remote name (from Hearth Cloud Drives).
    pub rclone_remote: String,
    /// When kind == "rclone" or "hearth_google", the folder path inside the remote.
    pub rclone_path: String,
    /// Full restic repository URI (e.g. "rclone:gdrive:Backups/cairn" or "/mnt/backup/repo").
    pub uri: String,
    /// "keyring" | "file" | "env"
    pub password_source: String,
    /// Path to password file when password_source == "file".
    pub password_file: String,
    /// Extra environment variables (e.g. RESTIC_COMPRESSION, AWS_DEFAULT_REGION).
    pub env: BTreeMap<String, String>,
    /// Extra CLI flags passed to restic commands on this repo.
    pub flags: Vec<String>,
    /// Automatically run `restic unlock` if a stale lock blocks a scheduled job.
    pub auto_unlock: bool,
    /// Optional scheduled prune policy.
    pub prune_policy: MaintenanceSchedule,
    /// Optional scheduled integrity check policy.
    pub check_policy: CheckSchedule,
    pub created_at: String,
}

impl Default for Repo {
    fn default() -> Self {
        Self {
            id: String::new(),
            name: String::new(),
            kind: "rclone".into(),
            hearth_account_id: String::new(),
            hearth_email: String::new(),
            rclone_remote: String::new(),
            rclone_path: "Backups/cairn".into(),
            uri: String::new(),
            password_source: "keyring".into(),
            password_file: String::new(),
            env: BTreeMap::new(),
            flags: Vec::new(),
            auto_unlock: true,
            prune_policy: MaintenanceSchedule {
                enabled: false,
                calendar: "Sun *-*-* 03:30:00".into(),
                max_unused: "5%".into(),
            },
            check_policy: CheckSchedule {
                enabled: false,
                calendar: "Mon *-*-* 04:00:00".into(),
                read_data_subset: "5%".into(),
            },
            created_at: Utc::now().to_rfc3339(),
        }
    }
}

impl Repo {
    /// Normalize URI from kind/rclone fields when kind is "rclone".
    pub fn normalize(&mut self) {
        self.name = self.name.trim().to_string();
        if self.id.trim().is_empty() {
            self.id = slugify(&self.name);
        } else {
            self.id = slugify(&self.id);
        }
        if self.kind == "hearth_google" && !self.hearth_account_id.trim().is_empty() {
            let path = self.rclone_path.trim().trim_start_matches('/').to_string();
            self.hearth_account_id = self.hearth_account_id.trim().to_string();
            self.hearth_email = self.hearth_email.trim().to_string();
            self.uri = if path.is_empty() {
                format!("rclone:{}:", crate::hearth::VIRTUAL_REMOTE)
            } else {
                format!("rclone:{}:{path}", crate::hearth::VIRTUAL_REMOTE)
            };
            self.rclone_path = path;
        } else if self.kind == "rclone" && !self.rclone_remote.trim().is_empty() {
            let remote = self.rclone_remote.trim().trim_end_matches(':').to_string();
            let path = self.rclone_path.trim().trim_start_matches('/').to_string();
            self.uri = if path.is_empty() {
                format!("rclone:{remote}:")
            } else {
                format!("rclone:{remote}:{path}")
            };
            self.rclone_remote = remote;
            self.rclone_path = path;
        } else {
            self.uri = self.uri.trim().to_string();
        }
        if self.created_at.is_empty() {
            self.created_at = Utc::now().to_rfc3339();
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct MaintenanceSchedule {
    pub enabled: bool,
    pub calendar: String,
    pub max_unused: String,
}

impl Default for MaintenanceSchedule {
    fn default() -> Self {
        Self {
            enabled: false,
            calendar: "Sun *-*-* 03:30:00".into(),
            max_unused: "5%".into(),
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct CheckSchedule {
    pub enabled: bool,
    pub calendar: String,
    pub read_data_subset: String,
}

impl Default for CheckSchedule {
    fn default() -> Self {
        Self {
            enabled: false,
            calendar: "Mon *-*-* 04:00:00".into(),
            read_data_subset: "5%".into(),
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Plan {
    pub id: String,
    pub name: String,
    pub repo_id: String,
    pub paths: Vec<String>,
    pub excludes: Vec<String>,
    pub exclude_caches: bool,
    pub one_file_system: bool,
    pub tags: Vec<String>,
    pub schedule: Schedule,
    pub retention: RetentionPolicy,
    pub hooks: Vec<Hook>,
    pub flags: Vec<String>,
    pub created_at: String,
}

impl Default for Plan {
    fn default() -> Self {
        Self {
            id: String::new(),
            name: String::new(),
            repo_id: String::new(),
            paths: Vec::new(),
            excludes: default_excludes(),
            exclude_caches: true,
            one_file_system: false,
            tags: Vec::new(),
            schedule: Schedule::default(),
            retention: RetentionPolicy::default(),
            hooks: Vec::new(),
            flags: Vec::new(),
            created_at: Utc::now().to_rfc3339(),
        }
    }
}

impl Plan {
    pub fn normalize(&mut self) {
        self.name = self.name.trim().to_string();
        if self.id.trim().is_empty() {
            self.id = slugify(&self.name);
        } else {
            self.id = slugify(&self.id);
        }
        self.paths = self
            .paths
            .iter()
            .map(|p| p.trim().to_string())
            .filter(|p| !p.is_empty())
            .collect();
        self.excludes = self
            .excludes
            .iter()
            .map(|p| p.trim().to_string())
            .filter(|p| !p.is_empty())
            .collect();
        self.tags = self
            .tags
            .iter()
            .map(|t| t.trim().to_string())
            .filter(|t| !t.is_empty())
            .collect();
        if self.created_at.is_empty() {
            self.created_at = Utc::now().to_rfc3339();
        }
    }

    /// Canonical tag added to every snapshot produced by this plan.
    pub fn plan_tag(&self) -> String {
        format!("cairn:plan:{}", self.id)
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Schedule {
    pub enabled: bool,
    /// "manual" | "hourly" | "daily" | "weekly" | "monthly" | "interval" | "calendar"
    pub preset: String,
    /// "HH:MM" for daily / weekly / monthly
    pub time: String,
    /// "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" for weekly
    pub weekday: String,
    /// 1..=28 for monthly
    pub day_of_month: u32,
    /// Hours between runs for "interval" preset
    pub interval_hours: u32,
    /// Custom systemd OnCalendar= expression for "calendar" preset
    pub on_calendar: String,
    /// Catch up missed backups after sleep/reboot (systemd Persistent=true)
    pub persistent: bool,
    /// Random jitter in seconds (systemd RandomizedDelaySec=)
    pub randomized_delay_sec: u32,
}

impl Default for Schedule {
    fn default() -> Self {
        Self {
            enabled: true,
            preset: "daily".into(),
            time: "02:00".into(),
            weekday: "Sun".into(),
            day_of_month: 1,
            interval_hours: 4,
            on_calendar: String::new(),
            persistent: true,
            randomized_delay_sec: 300,
        }
    }
}

impl Schedule {
    /// Convert this schedule to a systemd `OnCalendar=` expression (or None if manual/disabled).
    pub fn to_on_calendar(&self) -> Option<String> {
        if !self.enabled || self.preset == "manual" {
            return None;
        }
        let (hh, mm) = parse_hhmm(&self.time);
        match self.preset.as_str() {
            "hourly" => Some("hourly".into()),
            "daily" => Some(format!("*-*-* {hh:02}:{mm:02}:00")),
            "weekly" => {
                let day = normalize_weekday(&self.weekday);
                Some(format!("{day} *-*-* {hh:02}:{mm:02}:00"))
            }
            "monthly" => {
                let dom = self.day_of_month.clamp(1, 28);
                Some(format!("*-*-{dom:02} {hh:02}:{mm:02}:00"))
            }
            "interval" => {
                let h = self.interval_hours.clamp(1, 24);
                Some(format!("*-*-* 00/{h}:00:00"))
            }
            "calendar" => {
                let cal = self.on_calendar.trim();
                if cal.is_empty() {
                    None
                } else {
                    Some(cal.to_string())
                }
            }
            _ => None,
        }
    }

    pub fn human_summary(&self) -> String {
        if !self.enabled || self.preset == "manual" {
            return "Manual only".into();
        }
        match self.preset.as_str() {
            "hourly" => "Every hour".into(),
            "daily" => format!("Daily at {}", self.time),
            "weekly" => format!("Weekly on {} at {}", normalize_weekday(&self.weekday), self.time),
            "monthly" => format!("Monthly on day {} at {}", self.day_of_month.clamp(1, 28), self.time),
            "interval" => {
                let h = self.interval_hours.clamp(1, 24);
                if h == 1 {
                    "Every hour".into()
                } else {
                    format!("Every {h} hours")
                }
            }
            "calendar" => format!("Custom: {}", self.on_calendar.trim()),
            _ => "Manual only".into(),
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct RetentionPolicy {
    pub enabled: bool,
    /// "time_bucketed" | "count" | "none"
    pub mode: String,
    pub keep_last: Option<u32>,
    pub keep_hourly: Option<u32>,
    pub keep_daily: Option<u32>,
    pub keep_weekly: Option<u32>,
    pub keep_monthly: Option<u32>,
    pub keep_yearly: Option<u32>,
    pub keep_within: Option<String>,
    pub prune_after_forget: bool,
}

impl Default for RetentionPolicy {
    fn default() -> Self {
        Self {
            enabled: true,
            mode: "time_bucketed".into(),
            keep_last: Some(5),
            keep_hourly: Some(24),
            keep_daily: Some(14),
            keep_weekly: Some(8),
            keep_monthly: Some(12),
            keep_yearly: Some(3),
            keep_within: None,
            prune_after_forget: false,
        }
    }
}

impl RetentionPolicy {
    pub fn to_restic_args(&self) -> Vec<String> {
        let mut args = Vec::new();
        if !self.enabled || self.mode == "none" {
            return args;
        }
        if self.mode == "count" {
            if let Some(n) = self.keep_last.filter(|&n| n > 0) {
                args.push("--keep-last".into());
                args.push(n.to_string());
            }
            return args;
        }
        for (flag, val) in [
            ("--keep-last", self.keep_last),
            ("--keep-hourly", self.keep_hourly),
            ("--keep-daily", self.keep_daily),
            ("--keep-weekly", self.keep_weekly),
            ("--keep-monthly", self.keep_monthly),
            ("--keep-yearly", self.keep_yearly),
        ] {
            if let Some(n) = val.filter(|&n| n > 0) {
                args.push(flag.into());
                args.push(n.to_string());
            }
        }
        if let Some(w) = self.keep_within.as_deref().map(str::trim).filter(|s| !s.is_empty()) {
            args.push("--keep-within".into());
            args.push(w.to_string());
        }
        args
    }

    pub fn human_summary(&self) -> String {
        if !self.enabled || self.mode == "none" {
            return "Keep all snapshots".into();
        }
        if self.mode == "count" {
            return match self.keep_last {
                Some(n) if n > 0 => format!("Keep last {n} snapshots"),
                _ => "Keep all snapshots".into(),
            };
        }
        let mut parts = Vec::new();
        for (label, val) in [
            ("last", self.keep_last),
            ("hourly", self.keep_hourly),
            ("daily", self.keep_daily),
            ("weekly", self.keep_weekly),
            ("monthly", self.keep_monthly),
            ("yearly", self.keep_yearly),
        ] {
            if let Some(n) = val.filter(|&n| n > 0) {
                parts.push(format!("{n} {label}"));
            }
        }
        if let Some(w) = self.keep_within.as_deref().map(str::trim).filter(|s| !s.is_empty()) {
            parts.push(format!("within {w}"));
        }
        if parts.is_empty() {
            "Keep all snapshots".into()
        } else {
            format!("Keep {}", parts.join(", "))
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct Hook {
    /// "before_backup" | "after_backup" | "on_error" | "on_success"
    pub condition: String,
    pub command: String,
}

impl Default for Hook {
    fn default() -> Self {
        Self {
            condition: "after_backup".into(),
            command: String::new(),
        }
    }
}

pub fn default_excludes() -> Vec<String> {
    vec![
        "**/.cache/**".into(),
        "**/node_modules/**".into(),
        "**/target/debug/**".into(),
        "**/target/release/**".into(),
        "**/.Trash*/**".into(),
        "**/Trash/**".into(),
    ]
}

pub fn exclude_presets() -> Vec<(&'static str, &'static str, &'static [&'static str])> {
    vec![
        ("Caches", "Browser, app, and thumbnail caches", &["**/.cache/**", "**/*Cache*/**", "**/Cache/**"]),
        ("Node.js", "node_modules folders", &["**/node_modules/**"]),
        ("Rust Builds", "Cargo target directories", &["**/target/debug/**", "**/target/release/**", "**/target/cxxqt/**"]),
        ("Python", "Virtualenvs and __pycache__", &["**/.venv/**", "**/venv/**", "**/__pycache__/**", "**/*.pyc"]),
        ("Trash", "Desktop trash folders", &["**/.local/share/Trash/**", "**/.Trash*/**"]),
        ("VM & Containers", "Large disk images", &["**/*.qcow2", "**/*.vdi", "**/*.vmdk", "**/*.iso"]),
    ]
}

pub fn slugify(input: &str) -> String {
    let mut out = String::new();
    let mut prev_dash = false;
    for ch in input.chars() {
        if ch.is_ascii_alphanumeric() {
            out.push(ch.to_ascii_lowercase());
            prev_dash = false;
        } else if !prev_dash && !out.is_empty() {
            out.push('-');
            prev_dash = true;
        }
    }
    let trimmed = out.trim_matches('-').to_string();
    if trimmed.is_empty() {
        "item".into()
    } else {
        trimmed
    }
}

fn parse_hhmm(s: &str) -> (u32, u32) {
    let mut parts = s.trim().split(':');
    let h = parts.next().and_then(|x| x.parse::<u32>().ok()).unwrap_or(2).min(23);
    let m = parts.next().and_then(|x| x.parse::<u32>().ok()).unwrap_or(0).min(59);
    (h, m)
}

fn normalize_weekday(s: &str) -> &'static str {
    match s.trim().to_ascii_lowercase().get(0..3) {
        Some("mon") => "Mon",
        Some("tue") => "Tue",
        Some("wed") => "Wed",
        Some("thu") => "Thu",
        Some("fri") => "Fri",
        Some("sat") => "Sat",
        _ => "Sun",
    }
}

impl Config {
    pub fn load() -> Result<Self> {
        Self::load_from(&paths::config_file())
    }

    pub fn load_from(path: &Path) -> Result<Self> {
        if !path.exists() {
            return Ok(Self::default());
        }
        let text = fs::read_to_string(path)
            .with_context(|| format!("reading {}", path.display()))?;
        let mut cfg: Config = serde_json::from_str(&text)
            .with_context(|| format!("parsing {}", path.display()))?;
        for r in &mut cfg.repos {
            r.normalize();
        }
        for p in &mut cfg.plans {
            p.normalize();
        }
        for b in &mut cfg.btrfs_plans {
            b.normalize();
        }
        Ok(cfg)
    }

    pub fn save(&self) -> Result<()> {
        self.save_to(&paths::config_file())
    }

    pub fn save_to(&self, path: &Path) -> Result<()> {
        if let Some(dir) = path.parent() {
            fs::create_dir_all(dir)?;
        }
        let data = serde_json::to_string_pretty(self)?;
        let tmp = path.with_extension("json.tmp");
        fs::write(&tmp, data)?;
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt;
            let _ = fs::set_permissions(&tmp, fs::Permissions::from_mode(0o600));
        }
        fs::rename(&tmp, path)?;
        Ok(())
    }

    pub fn repo(&self, id: &str) -> Option<&Repo> {
        self.repos.iter().find(|r| r.id == id)
    }

    pub fn plan(&self, id: &str) -> Option<&Plan> {
        self.plans.iter().find(|p| p.id == id)
    }

    pub fn upsert_repo(&mut self, mut repo: Repo) -> Result<Repo> {
        repo.normalize();
        if repo.name.is_empty() {
            bail!("Repository name cannot be empty.");
        }
        if repo.uri.is_empty() {
            bail!("Repository destination cannot be empty.");
        }
        if let Some(existing) = self.repos.iter_mut().find(|r| r.id == repo.id) {
            *existing = repo.clone();
        } else {
            // Ensure unique id
            let base = repo.id.clone();
            let mut n = 2;
            while self.repos.iter().any(|r| r.id == repo.id) {
                repo.id = format!("{base}-{n}");
                n += 1;
            }
            self.repos.push(repo.clone());
        }
        Ok(repo)
    }

    pub fn remove_repo(&mut self, id: &str) -> Result<()> {
        if self.plans.iter().any(|p| p.repo_id == id) {
            bail!("Remove or reassign backup plans using this repository first.");
        }
        let before = self.repos.len();
        self.repos.retain(|r| r.id != id);
        if self.repos.len() == before {
            bail!("Repository '{id}' not found.");
        }
        Ok(())
    }

    pub fn upsert_plan(&mut self, mut plan: Plan) -> Result<Plan> {
        plan.normalize();
        if plan.name.is_empty() {
            bail!("Plan name cannot be empty.");
        }
        if self.repo(&plan.repo_id).is_none() {
            bail!("Choose a repository for this backup plan.");
        }
        if plan.paths.is_empty() {
            bail!("Add at least one folder or file to back up.");
        }
        if let Some(existing) = self.plans.iter_mut().find(|p| p.id == plan.id) {
            *existing = plan.clone();
        } else {
            let base = plan.id.clone();
            let mut n = 2;
            while self.plans.iter().any(|p| p.id == plan.id) {
                plan.id = format!("{base}-{n}");
                n += 1;
            }
            self.plans.push(plan.clone());
        }
        Ok(plan)
    }

    pub fn remove_plan(&mut self, id: &str) -> Result<()> {
        let before = self.plans.len();
        self.plans.retain(|p| p.id != id);
        if self.plans.len() == before {
            bail!("Backup plan '{id}' not found.");
        }
        Ok(())
    }

    pub fn btrfs_plan(&self, id: &str) -> Option<&BtrfsPlan> {
        self.btrfs_plans.iter().find(|p| p.id == id)
    }

    pub fn upsert_btrfs_plan(&mut self, mut plan: BtrfsPlan) -> Result<BtrfsPlan> {
        plan.normalize();
        if plan.name.is_empty() {
            bail!("Btrfs snapshot plan name cannot be empty.");
        }
        if plan.source_subvolume.is_empty() {
            bail!("Source subvolume path cannot be empty.");
        }
        if plan.snapshot_dir.is_empty() {
            bail!("Snapshot destination folder cannot be empty.");
        }
        if let Some(existing) = self.btrfs_plans.iter_mut().find(|p| p.id == plan.id) {
            *existing = plan.clone();
        } else {
            let base = plan.id.clone();
            let mut n = 2;
            while self.btrfs_plans.iter().any(|p| p.id == plan.id) {
                plan.id = format!("{base}-{n}");
                n += 1;
            }
            self.btrfs_plans.push(plan.clone());
        }
        Ok(plan)
    }

    pub fn remove_btrfs_plan(&mut self, id: &str) -> Result<()> {
        let before = self.btrfs_plans.len();
        self.btrfs_plans.retain(|p| p.id != id);
        if self.btrfs_plans.len() == before {
            bail!("Btrfs snapshot plan '{id}' not found.");
        }
        Ok(())
    }
}
