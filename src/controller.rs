//! `Cairn` QObject controller implementations: off-thread RPC dispatch, live
//! progress watching across GUI/CLI/systemd runs, and desktop helpers.

use crate::bridge::ffi;
use crate::desktop;
use anyhow::{anyhow, bail, Result};
use cairn_core::config::{BtrfsPlan, Config, Plan, Repo, Settings};
use cairn_core::db::Db;
use cairn_core::{btrfs, hearth, live, paths, rclone, restic, secrets, systemd};
use cxx_qt::{CxxQtType, Threading};
use cxx_qt_lib::QString;
use serde_json::{json, Value};
use std::pin::Pin;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Arc;
use std::time::{Duration, SystemTime};

fn qs(s: &str) -> QString {
    QString::from(s)
}

pub struct CairnRust {
    pub(crate) status_json: QString,
    pub(crate) live_json: QString,
    started: bool,
    pending: Arc<AtomicBool>,
}

impl Default for CairnRust {
    fn default() -> Self {
        CairnRust {
            status_json: qs("{}"),
            live_json: qs("[]"),
            started: false,
            pending: Arc::new(AtomicBool::new(false)),
        }
    }
}

type Qt = cxx_qt::CxxQtThread<ffi::Cairn>;

fn refresh_state(qt: Qt, pending: Arc<AtomicBool>, delay_ms: u64) {
    if pending.swap(true, Ordering::SeqCst) {
        return;
    }
    std::thread::spawn(move || {
        if delay_ms > 0 {
            std::thread::sleep(Duration::from_millis(delay_ms));
        }
        pending.store(false, Ordering::SeqCst);
        if let Ok(v) = cairn_core::full_state_json() {
            let live_t = v["live"].to_string();
            let t = v.to_string();
            let _ = qt.queue(move |mut s| {
                if s.status_json().to_string() != t {
                    s.as_mut().set_status_json(qs(&t));
                }
                if s.live_json().to_string() != live_t {
                    s.as_mut().set_live_json(qs(&live_t));
                }
            });
        }
    });
}

fn file_mtime(p: &std::path::Path) -> Option<SystemTime> {
    std::fs::metadata(p).ok().and_then(|m| m.modified().ok())
}

impl ffi::Cairn {
    fn answer(&self, key: &QString, f: impl FnOnce() -> Value + Send + 'static) {
        let key = key.to_string();
        let qt = self.qt_thread();
        std::thread::spawn(move || {
            let v = f().to_string();
            let _ = qt.queue(move |s| s.async_reply(qs(&key), qs(&v)));
        });
    }

    pub fn start(mut self: Pin<&mut Self>) {
        if self.rust().started {
            return;
        }
        self.as_mut().rust_mut().started = true;
        let qt = self.qt_thread();
        crate::single::attach(qt.clone());
        let pending = self.rust().pending.clone();
        refresh_state(qt.clone(), pending.clone(), 0);

        // Background watcher: detects live operations (including systemd timer
        // or CLI runs) and DB/config changes without polling restic.
        std::thread::Builder::new()
            .name("cairn-watch".into())
            .spawn(move || {
                let mut last_live = String::new();
                let mut had_live = false;
                let mut last_cfg_m = file_mtime(&paths::config_file());
                let mut last_db_m = file_mtime(&paths::db_file());
                loop {
                    std::thread::sleep(Duration::from_millis(500));
                    let live_ops = live::list_live();
                    let now_live = serde_json::to_string(&live_ops).unwrap_or_else(|_| "[]".into());
                    let is_live = !live_ops.is_empty();
                    if now_live != last_live {
                        let send_live = now_live.clone();
                        let _ = qt.queue(move |mut s| s.as_mut().set_live_json(qs(&send_live)));
                        last_live = now_live;
                    }
                    let cfg_m = file_mtime(&paths::config_file());
                    let db_m = file_mtime(&paths::db_file());
                    if (had_live && !is_live) || cfg_m != last_cfg_m || db_m != last_db_m {
                        last_cfg_m = cfg_m;
                        last_db_m = db_m;
                        refresh_state(qt.clone(), pending.clone(), 150);
                    }
                    had_live = is_live;
                }
            })
            .ok();
    }

    pub fn refresh(&self) {
        refresh_state(self.qt_thread(), self.rust().pending.clone(), 0);
    }

    pub fn call(&self, key: &QString, cmd: &QString, args_json: &QString) {
        let cmd = cmd.to_string();
        let args: Value = serde_json::from_str(&args_json.to_string()).unwrap_or(json!({}));
        let qt = self.qt_thread();
        let pending = self.rust().pending.clone();
        self.answer(key, move || match dispatch(&cmd, args, qt, pending) {
            Ok(v) => json!({"ok": true, "result": v}),
            Err(e) => json!({"ok": false, "error": format!("{e:#}")}),
        });
    }

    pub fn choose_folder(&self, key: &QString, current: &QString) {
        let cur = current.to_string();
        self.answer(key, move || match desktop::choose_folder(&cur) {
            Ok(Some(f)) => json!({"folder": f}),
            Ok(None) => json!({"cancelled": true}),
            Err(e) => json!({"error": e.to_string()}),
        });
    }

    pub fn open_path(&self, path: &QString) {
        let p = path.to_string();
        std::thread::spawn(move || desktop::open_file(&p));
    }

    pub fn show_in_files(&self, path: &QString) {
        let p = path.to_string();
        std::thread::spawn(move || desktop::show_in_file_manager(&p));
    }

    pub fn open_url(&self, url: &QString) {
        let u = url.to_string();
        std::thread::spawn(move || desktop::open_file(&u));
    }

    pub fn copy_text(&self, text: &QString) {
        ffi::cairn_copy_text(text);
    }

    pub fn env(&self, name: &QString) -> QString {
        qs(&std::env::var(name.to_string()).unwrap_or_default())
    }

    pub fn set_icon_theme(&self, dark: bool) {
        ffi::cairn_set_icon_theme(dark);
    }

    pub fn grab_windows(&self, path: &QString) {
        ffi::cairn_grab_windows(path);
    }
}

pub fn activate(s: Pin<&mut ffi::Cairn>, req: String) {
    if let Some(t) = serde_json::from_str::<Value>(&req)
        .ok()
        .and_then(|v| v["token"].as_str().map(str::to_string))
        .filter(|t| !t.is_empty())
    {
        std::env::set_var("XDG_ACTIVATION_TOKEN", t);
    }
    s.activate_requested(qs(&req));
}

fn dispatch(cmd: &str, args: Value, qt: Qt, pending: Arc<AtomicBool>) -> Result<Value> {
    match cmd {
        "generate_password" => Ok(json!({ "password": secrets::generate_password() })),

        "rclone_remotes" => {
            let cfg = Config::load()?;
            Ok(serde_json::to_value(rclone::list_remotes(&cfg.settings.rclone_binary))?)
        }

        "rclone_ls" => {
            let cfg = Config::load()?;
            let remote = args["remote"].as_str().unwrap_or("");
            let path = args["path"].as_str().unwrap_or("").trim().trim_matches('/');
            match rclone::list_dirs(&cfg.settings.rclone_binary, remote, path) {
                Ok(dirs) => Ok(json!({ "dirs": dirs, "listed_path": path })),
                Err(_) if !path.is_empty() => {
                    // Path doesn't exist yet (e.g. new repo subfolder or unpicked bucket):
                    // fall back to listing top-level folders/buckets so the user can pick one.
                    let dirs = rclone::list_dirs(&cfg.settings.rclone_binary, remote, "")?;
                    Ok(json!({ "dirs": dirs, "listed_path": "" }))
                }
                Err(e) => Err(e),
            }
        }

        "hearth_google_ls" => {
            let cfg = Config::load()?;
            let acc_id = args["account_id"].as_str().unwrap_or("");
            let path = args["path"].as_str().unwrap_or("").trim().trim_matches('/');
            let he = hearth::HearthDriveEnv::start(acc_id)?;
            match rclone::list_dirs_with_env(
                &cfg.settings.rclone_binary,
                hearth::VIRTUAL_REMOTE,
                path,
                he.env_vars(),
            ) {
                Ok(dirs) => Ok(json!({ "dirs": dirs, "listed_path": path })),
                Err(_) if !path.is_empty() => {
                    let dirs = rclone::list_dirs_with_env(
                        &cfg.settings.rclone_binary,
                        hearth::VIRTUAL_REMOTE,
                        "",
                        he.env_vars(),
                    )?;
                    Ok(json!({ "dirs": dirs, "listed_path": "" }))
                }
                Err(e) => Err(e),
            }
        }

        "hearth_google_signin" => {
            let acc_id = args["account_id"].as_str().unwrap_or("");
            hearth::sign_in_again(acc_id)?;
            Ok(json!({ "started": true }))
        }

        "rclone_test" => {
            let cfg = Config::load()?;
            let remote = args["remote"].as_str().unwrap_or("");
            let msg = rclone::test_remote(&cfg.settings.rclone_binary, remote)?;
            Ok(json!({ "message": msg }))
        }

        "open_hearth_cloud_drives" => {
            let arg = args["arg"].as_str().unwrap_or("clouddrives:add");
            let opened = rclone::open_hearth_cloud_drives(arg);
            Ok(json!({ "opened": opened }))
        }

        "test_repo" => {
            let cfg = Config::load()?;
            let mut repo: Repo = serde_json::from_value(args["repo"].clone())?;
            repo.normalize();
            let pw = args["password"].as_str();
            let res = restic::test_repo(&cfg, &repo, pw);
            Ok(serde_json::to_value(res)?)
        }

        "save_repo" => {
            let mut cfg = Config::load()?;
            let repo: Repo = serde_json::from_value(args["repo"].clone())?;
            let was_existing = !repo.id.is_empty() && cfg.repo(&repo.id).is_some();
            let pw = args["password"].as_str().unwrap_or("").to_string();
            let do_init = args["init"].as_bool().unwrap_or(false);
            let saved = cfg.upsert_repo(repo)?;
            // Initialize before persisting new repos so a failed init (e.g. bad bucket name)
            // never leaves a half-configured repo behind in config.json.
            if do_init {
                restic::init_repo(&cfg, &saved, if pw.is_empty() { None } else { Some(&pw) })?;
            }
            if !pw.is_empty() && saved.password_source == "keyring" {
                secrets::save_password(&saved.id, &saved.name, &pw)?;
            } else if !was_existing && saved.password_source == "keyring" && !secrets::has_password(&saved) {
                bail!("Enter or generate a repository password.");
            }
            cfg.save()?;
            if cfg.settings.systemd_auto_sync {
                let _ = systemd::sync_timers(&cfg);
            }
            if !do_init {
                // Imported existing repository: immediately fetch snapshots in the background.
                let cfg_bg = cfg.clone();
                let repo_bg = saved.clone();
                let qt_bg = qt.clone();
                let pend_bg = pending.clone();
                std::thread::spawn(move || {
                    let _ = restic::refresh_snapshots(&cfg_bg, &repo_bg);
                    refresh_state(qt_bg, pend_bg, 50);
                });
            }
            refresh_state(qt, pending, 50);
            Ok(serde_json::to_value(saved)?)
        }

        "delete_repo" => {
            let id = args["id"].as_str().ok_or_else(|| anyhow!("missing id"))?;
            let mut cfg = Config::load()?;
            cfg.remove_repo(id)?;
            cfg.save()?;
            secrets::delete_password(id);
            if let Ok(db) = Db::open() {
                let _ = db.delete_repo_cache(id);
            }
            if cfg.settings.systemd_auto_sync {
                let _ = systemd::sync_timers(&cfg);
            }
            refresh_state(qt, pending, 50);
            Ok(json!({ "deleted": id }))
        }

        "init_repo" => {
            let id = args["id"].as_str().ok_or_else(|| anyhow!("missing id"))?;
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository not found"))?;
            let op_id = restic::init_repo(&cfg, repo, None)?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "op_id": op_id }))
        }

        "save_plan" => {
            let mut cfg = Config::load()?;
            let plan: Plan = serde_json::from_value(args["plan"].clone())?;
            let saved = cfg.upsert_plan(plan)?;
            cfg.save()?;
            let sync = if cfg.settings.systemd_auto_sync {
                systemd::sync_timers(&cfg).ok()
            } else {
                None
            };
            refresh_state(qt, pending, 50);
            Ok(json!({ "plan": saved, "systemd": sync }))
        }

        "delete_plan" => {
            let id = args["id"].as_str().ok_or_else(|| anyhow!("missing id"))?;
            let mut cfg = Config::load()?;
            cfg.remove_plan(id)?;
            cfg.save()?;
            if cfg.settings.systemd_auto_sync {
                let _ = systemd::sync_timers(&cfg);
            }
            refresh_state(qt, pending, 50);
            Ok(json!({ "deleted": id }))
        }

        "run_plan" => {
            let id = args["id"].as_str().ok_or_else(|| anyhow!("missing id"))?;
            let dry_run = args["dry_run"].as_bool().unwrap_or(false);
            let cfg = Config::load()?;
            let plan = cfg.plan(id).ok_or_else(|| anyhow!("Plan not found"))?;
            let outcome = restic::run_plan(&cfg, plan, "manual", dry_run, None)?;
            refresh_state(qt, pending, 50);
            if outcome.status == "error" {
                bail!("{}", outcome.error);
            }
            Ok(serde_json::to_value(outcome)?)
        }

        "refresh_snapshots" => {
            let id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository not found"))?;
            let snaps = restic::refresh_snapshots(&cfg, repo)?;
            refresh_state(qt, pending, 50);
            Ok(serde_json::to_value(snaps)?)
        }

        "ls_snapshot" => {
            let repo_id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let snap_id = args["snapshot_id"].as_str().ok_or_else(|| anyhow!("missing snapshot_id"))?;
            let path = args["path"].as_str().unwrap_or("/");
            let cfg = Config::load()?;
            let repo = cfg.repo(repo_id).ok_or_else(|| anyhow!("Repository not found"))?;
            let nodes = restic::ls_snapshot(&cfg, repo, snap_id, path)?;
            Ok(json!({ "nodes": nodes }))
        }

        "open_snapshot_in_files" => {
            let repo_id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let snap_id = args["snapshot_id"].as_str().ok_or_else(|| anyhow!("missing snapshot_id"))?;
            let path = args["path"].as_str().unwrap_or("/");
            let cfg = Config::load()?;
            let repo = cfg.repo(repo_id).ok_or_else(|| anyhow!("Repository not found"))?;
            let local = cairn_core::mount_browse::snapshot_dir_path(&cfg, repo, snap_id, path)?;
            let local_s = local.to_string_lossy().into_owned();
            desktop::open_file(&local_s);
            Ok(json!({ "path": local_s }))
        }

        "restore_snapshot" => {
            let repo_id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let snap_id = args["snapshot_id"].as_str().ok_or_else(|| anyhow!("missing snapshot_id"))?;
            let target = args["target"].as_str().ok_or_else(|| anyhow!("missing target"))?;
            let includes: Vec<String> = args["includes"]
                .as_array()
                .map(|a| a.iter().filter_map(|v| v.as_str().map(str::to_string)).collect())
                .unwrap_or_default();
            let cfg = Config::load()?;
            let repo = cfg.repo(repo_id).ok_or_else(|| anyhow!("Repository not found"))?;
            let op_id = restic::restore_snapshot(&cfg, repo, snap_id, target, &includes, "manual")?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "op_id": op_id, "target": target }))
        }

        "forget_snapshot" => {
            let repo_id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let snap_id = args["snapshot_id"].as_str().ok_or_else(|| anyhow!("missing snapshot_id"))?;
            let prune = args["prune"].as_bool().unwrap_or(false);
            let cfg = Config::load()?;
            let repo = cfg.repo(repo_id).ok_or_else(|| anyhow!("Repository not found"))?;
            let op_id = restic::forget_snapshot(&cfg, repo, snap_id, prune)?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "op_id": op_id }))
        }

        "forget_plan" => {
            let plan_id = args["plan_id"].as_str().ok_or_else(|| anyhow!("missing plan_id"))?;
            let cfg = Config::load()?;
            let plan = cfg.plan(plan_id).ok_or_else(|| anyhow!("Plan not found"))?;
            let repo = cfg.repo(&plan.repo_id).ok_or_else(|| anyhow!("Repository not found"))?;
            let op_id = restic::forget_plan(&cfg, repo, plan, "manual")?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "op_id": op_id }))
        }

        "prune_repo" => {
            let id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository not found"))?;
            let op_id = restic::prune_repo(&cfg, repo, "manual")?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "op_id": op_id }))
        }

        "check_repo" => {
            let id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let subset = args["subset"].as_str();
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository not found"))?;
            let op_id = restic::check_repo(&cfg, repo, subset, "manual")?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "op_id": op_id }))
        }

        "unlock_repo" => {
            let id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository not found"))?;
            let op_id = restic::unlock_repo(&cfg, repo, "manual")?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "op_id": op_id }))
        }

        "stats_repo" => {
            let id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository not found"))?;
            let st = restic::stats_repo(&cfg, repo)?;
            refresh_state(qt, pending, 50);
            Ok(serde_json::to_value(st)?)
        }

        "raw_command" => {
            let id = args["repo_id"].as_str().ok_or_else(|| anyhow!("missing repo_id"))?;
            let raw = args["command"].as_str().unwrap_or("").trim();
            let parts = split_shell_words(raw);
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository not found"))?;
            let (code, output) = restic::raw_command(&cfg, repo, &parts)?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "code": code, "output": output }))
        }

        "cancel_op" => {
            let id = args["op_id"].as_i64().ok_or_else(|| anyhow!("missing op_id"))?;
            live::cancel_op(id)?;
            Ok(json!({ "cancelled": id }))
        }

        "get_operation" => {
            let id = args["op_id"].as_i64().ok_or_else(|| anyhow!("missing op_id"))?;
            let db = Db::open()?;
            let op = db.get_operation(id)?;
            Ok(serde_json::to_value(op)?)
        }

        "delete_operation" => {
            let id = args["op_id"].as_i64().ok_or_else(|| anyhow!("missing op_id"))?;
            let db = Db::open()?;
            let removed = db.delete_operation(id)?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "removed": removed }))
        }

        "clear_errors" => {
            let db = Db::open()?;
            let removed = db.clear_errors()?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "removed": removed }))
        }

        "clear_operations" => {
            let db = Db::open()?;
            let removed = db.clear_operations()?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "removed": removed }))
        }

        "sync_timers" => {
            let cfg = Config::load()?;
            let rep = systemd::sync_timers(&cfg)?;
            refresh_state(qt, pending, 50);
            Ok(serde_json::to_value(rep)?)
        }

        "validate_calendar" => {
            let expr = args["expr"].as_str().unwrap_or("");
            let (norm, next) = systemd::validate_calendar(expr)?;
            Ok(json!({ "normalized": norm, "next": next }))
        }

        "read_unit_file" => {
            let path = args["path"].as_str().unwrap_or("");
            let content = std::fs::read_to_string(path).unwrap_or_else(|_| "(Unit file not generated yet — click Sync Timers)".into());
            Ok(json!({ "content": content }))
        }

        "save_settings" => {
            let mut cfg = Config::load()?;
            let s: Settings = serde_json::from_value(args["settings"].clone())?;
            cfg.settings = s;
            cfg.save()?;
            if cfg.settings.systemd_auto_sync {
                let _ = systemd::sync_timers(&cfg);
            }
            refresh_state(qt, pending, 50);
            Ok(serde_json::to_value(&cfg.settings)?)
        }

        "save_btrfs_plan" => {
            let mut cfg = Config::load()?;
            let plan: BtrfsPlan = serde_json::from_value(args["plan"].clone())?;
            let saved = cfg.upsert_btrfs_plan(plan)?;
            cfg.save()?;
            let sync = if cfg.settings.systemd_auto_sync {
                systemd::sync_timers(&cfg).ok()
            } else {
                None
            };
            refresh_state(qt, pending, 50);
            Ok(json!({ "plan": saved, "systemd": sync }))
        }

        "delete_btrfs_plan" => {
            let id = args["id"].as_str().ok_or_else(|| anyhow!("missing id"))?;
            let mut cfg = Config::load()?;
            cfg.remove_btrfs_plan(id)?;
            cfg.save()?;
            if cfg.settings.systemd_auto_sync {
                let _ = systemd::sync_timers(&cfg);
            }
            refresh_state(qt, pending, 50);
            Ok(json!({ "deleted": id }))
        }

        "btrfs_snap" => {
            let id = args["id"].as_str().ok_or_else(|| anyhow!("missing id"))?;
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, id)?;
            let snap = btrfs::take_snapshot(&cfg, plan, "manual")?;
            refresh_state(qt, pending, 50);
            Ok(serde_json::to_value(snap)?)
        }

        "btrfs_retention" => {
            let id = args["id"].as_str().ok_or_else(|| anyhow!("missing id"))?;
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, id)?;
            let removed = btrfs::apply_retention(plan)?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "removed": removed }))
        }

        "btrfs_ls" => {
            let id = args["plan_id"].as_str().ok_or_else(|| anyhow!("missing plan_id"))?;
            let snap = args["snapshot"].as_str().ok_or_else(|| anyhow!("missing snapshot"))?;
            let path = args["path"].as_str().unwrap_or("/");
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, id)?;
            let nodes = btrfs::ls_snapshot(plan, snap, path)?;
            Ok(json!({ "nodes": nodes }))
        }

        "btrfs_restore" => {
            let id = args["plan_id"].as_str().ok_or_else(|| anyhow!("missing plan_id"))?;
            let snap = args["snapshot"].as_str().ok_or_else(|| anyhow!("missing snapshot"))?;
            let target = args["target"].as_str().ok_or_else(|| anyhow!("missing target"))?;
            let paths: Vec<String> = args["paths"]
                .as_array()
                .map(|a| a.iter().filter_map(|v| v.as_str().map(str::to_string)).collect())
                .unwrap_or_default();
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, id)?;
            let op_id = btrfs::restore_files(plan, snap, target, &paths)?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "op_id": op_id, "target": target }))
        }

        "btrfs_delete_snapshot" => {
            let id = args["plan_id"].as_str().ok_or_else(|| anyhow!("missing plan_id"))?;
            let snap = args["snapshot"].as_str().ok_or_else(|| anyhow!("missing snapshot"))?;
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, id)?;
            btrfs::delete_snapshot(plan, snap)?;
            refresh_state(qt, pending, 50);
            Ok(json!({ "deleted": snap }))
        }

        "btrfs_clone_writable" => {
            let id = args["plan_id"].as_str().ok_or_else(|| anyhow!("missing plan_id"))?;
            let snap = args["snapshot"].as_str().ok_or_else(|| anyhow!("missing snapshot"))?;
            let target = args["target"].as_str().ok_or_else(|| anyhow!("missing target"))?;
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, id)?;
            btrfs::clone_writable(plan, snap, target)?;
            Ok(json!({ "target": target }))
        }

        other => bail!("unknown command '{other}'"),
    }
}

fn split_shell_words(s: &str) -> Vec<String> {
    let mut out = Vec::new();
    let mut cur = String::new();
    let mut quote: Option<char> = None;
    for ch in s.chars() {
        match quote {
            Some(q) if ch == q => quote = None,
            Some(_) => cur.push(ch),
            None if ch == '\'' || ch == '"' => quote = Some(ch),
            None if ch.is_whitespace() => {
                if !cur.is_empty() {
                    out.push(std::mem::take(&mut cur));
                }
            }
            None => cur.push(ch),
        }
    }
    if !cur.is_empty() {
        out.push(cur);
    }
    out
}
