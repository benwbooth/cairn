//! `cairn-core`: Cairn's headless backup engine (no Qt dependencies).
//!
//! Coordinates restic repositories, Hearth rclone cloud drives, encrypted
//! password storage (oo7 Secret Service keyring + 0600 fallback), shared
//! SQLite history & snapshot cache, live progress tracking, desktop
//! notifications, and `systemd --user` timers.

pub mod btrfs;
pub mod calendar;
pub mod cli;
pub mod config;
pub mod db;
pub mod demo;
pub mod hearth;
pub mod live;
pub mod mount_browse;
pub mod notify;
pub mod paths;
pub mod rclone;
pub mod restic;
pub mod secrets;
pub mod systemd;

use anyhow::Result;
use serde_json::{json, Value};

/// Build the full status JSON snapshot consumed by both the Qt GUI and `cairn status --json`.
pub fn full_state_json() -> Result<Value> {
    let cfg = if std::env::var_os("CAIRN_DEMO").is_some() {
        demo::ensure_demo_setup()?
    } else {
        config::Config::load()?
    };
    let db = db::Db::open()?;
    let ops = db.list_operations(None, None, 100)?;
    let live_ops = live::list_live();
    let timers = systemd::list_timer_statuses(&cfg);
    let rclone_info = rclone::list_remotes(&cfg.settings.rclone_binary);
    let restic_ver = restic::version(&cfg).unwrap_or_default();

    let mut repos_out = Vec::new();
    for r in &cfg.repos {
        let stats = db.get_repo_stats(&r.id)?;
        let snaps = db.list_cached_snapshots(Some(&r.id), None)?;
        repos_out.push(json!({
            "repo": r,
            "has_password": secrets::has_password(r),
            "stats": stats,
            "snapshots_count": snaps.len(),
            "snapshots": snaps,
        }));
    }

    let mut plans_out = Vec::new();
    for p in &cfg.plans {
        let last = db.last_plan_backup(&p.id)?;
        let timer = timers
            .iter()
            .find(|t| t.kind == "plan" && t.target_id == p.id);
        let running = live_ops
            .iter()
            .find(|l| l.plan_id.as_deref() == Some(p.id.as_str()));
        let snaps = db.list_cached_snapshots(Some(&p.repo_id), Some(&p.id))?;
        plans_out.push(json!({
            "plan": p,
            "schedule_summary": p.schedule.human_summary(),
            "retention_summary": p.retention.human_summary(),
            "last_backup": last,
            "timer": timer,
            "running": running,
            "snapshots_count": snaps.len(),
        }));
    }

    let exclude_presets: Vec<Value> = config::exclude_presets()
        .into_iter()
        .map(|(name, desc, patterns)| {
            json!({
                "name": name,
                "description": desc,
                "patterns": patterns,
            })
        })
        .collect();

    let btrfs_info = btrfs::overview();
    let mut btrfs_out = Vec::new();
    for bp in &cfg.btrfs_plans {
        let snaps = btrfs::list_snapshots(bp);
        let timer = timers
            .iter()
            .find(|t| t.kind == "btrfs" && t.target_id == bp.id);
        btrfs_out.push(json!({
            "plan": bp,
            "schedule_summary": bp.schedule.human_summary(),
            "retention_summary": bp.retention_summary(),
            "timer": timer,
            "snapshots_count": snaps.len(),
            "snapshots": snaps,
        }));
    }

    Ok(json!({
        "config": cfg,
        "repos": repos_out,
        "plans": plans_out,
        "btrfs": btrfs_info,
        "btrfs_plans": btrfs_out,
        "operations": ops,
        "live": live_ops,
        "timers": timers,
        "scheduler_backend": systemd::scheduler_backend_name(),
        "rclone": rclone_info,
        "hearth_accounts": hearth::overview(),
        "restic_available": !restic_ver.is_empty(),
        "restic_version": restic_ver,
        "exclude_presets": exclude_presets,
    }))
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::sync::Mutex;
    use tempfile::TempDir;

    static ENV_LOCK: Mutex<()> = Mutex::new(());

    fn setup_env() -> TempDir {
        let dir = TempDir::new().unwrap();
        std::env::set_var("CAIRN_CONFIG_DIR", dir.path().join("config"));
        std::env::set_var("CAIRN_STATE_DIR", dir.path().join("state"));
        std::env::set_var("CAIRN_RUNTIME_DIR", dir.path().join("runtime"));
        std::env::set_var("CAIRN_SYSTEMD_DIR", dir.path().join("systemd"));
        std::env::set_var("XDG_CACHE_HOME", dir.path().join("cache"));
        std::env::set_var("CAIRN_NO_KEYRING", "1");
        std::env::set_var("CAIRN_NO_NOTIFY", "1");
        std::env::set_var("CAIRN_NO_SYSTEMCTL", "1");
        std::env::remove_var("CAIRN_DEMO");
        dir
    }

    #[test]
    fn schedule_and_retention_formatting() {
        let s = config::Schedule {
            enabled: true,
            preset: "daily".into(),
            time: "03:15".into(),
            ..Default::default()
        };
        assert_eq!(s.to_on_calendar().as_deref(), Some("*-*-* 03:15:00"));
        assert_eq!(s.human_summary(), "Daily at 03:15");

        let w = config::Schedule {
            enabled: true,
            preset: "weekly".into(),
            weekday: "wed".into(),
            time: "22:30".into(),
            ..Default::default()
        };
        assert_eq!(w.to_on_calendar().as_deref(), Some("Wed *-*-* 22:30:00"));

        let ret = config::RetentionPolicy::default();
        let args = ret.to_restic_args();
        assert!(args.contains(&"--keep-daily".to_string()));
        assert!(args.contains(&"14".to_string()));
    }

    #[test]
    fn systemd_unit_generation_and_cleanup() {
        let _g = ENV_LOCK.lock().unwrap();
        let dir = setup_env();
        let mut cfg = config::Config::default();
        let repo = cfg
            .upsert_repo(config::Repo {
                name: "Local Test".into(),
                kind: "local".into(),
                uri: dir.path().join("repo").to_string_lossy().into_owned(),
                prune_policy: config::MaintenanceSchedule {
                    enabled: true,
                    calendar: "Sun *-*-* 03:00:00".into(),
                    max_unused: "5%".into(),
                },
                ..Default::default()
            })
            .unwrap();
        cfg.upsert_plan(config::Plan {
            name: "Docs".into(),
            repo_id: repo.id.clone(),
            paths: vec!["/tmp".into()],
            ..Default::default()
        })
        .unwrap();

        let rep = systemd::sync_timers(&cfg).unwrap();
        #[cfg(target_os = "linux")]
        {
            assert!(rep.enabled.contains(&"cairn-plan-docs.timer".to_string()));
            assert!(rep.enabled.contains(&"cairn-prune-local-test.timer".to_string()));
            assert!(dir.path().join("systemd/cairn-plan-docs.timer").exists());
            assert!(dir.path().join("systemd/cairn-plan-docs.service").exists());
        }
        #[cfg(target_os = "macos")]
        {
            assert!(rep.enabled.contains(&"io.github.benwbooth.cairn-plan-docs.plist".to_string()));
            assert!(rep.enabled.contains(&"io.github.benwbooth.cairn-prune-local-test.plist".to_string()));
            assert!(dir.path().join("systemd/io.github.benwbooth.cairn-plan-docs.plist").exists());
        }
        #[cfg(target_os = "windows")]
        {
            assert!(rep.enabled.contains(&"\\Cairn\\cairn-plan-docs".to_string()));
            assert!(rep.enabled.contains(&"\\Cairn\\cairn-prune-local-test".to_string()));
            assert!(dir.path().join("systemd/cairn-plan-docs.xml").exists());
        }

        // Disabling removes obsolete units cleanly
        cfg.plans[0].schedule.enabled = false;
        let rep2 = systemd::sync_timers(&cfg).unwrap();
        #[cfg(target_os = "linux")]
        {
            assert!(rep2.removed.contains(&"cairn-plan-docs.timer".to_string()));
            assert!(!dir.path().join("systemd/cairn-plan-docs.timer").exists());
        }
        #[cfg(target_os = "macos")]
        {
            assert!(rep2.removed.contains(&"io.github.benwbooth.cairn-plan-docs.plist".to_string()));
            assert!(!dir.path().join("systemd/io.github.benwbooth.cairn-plan-docs.plist").exists());
        }
        #[cfg(target_os = "windows")]
        {
            assert!(rep2.removed.contains(&"\\Cairn\\cairn-plan-docs".to_string()));
            assert!(!dir.path().join("systemd/cairn-plan-docs.xml").exists());
        }
    }

    #[test]
    fn restic_end_to_end_backup_browse_restore_forget() {
        let _g = ENV_LOCK.lock().unwrap();
        let dir = setup_env();
        let cfg_check = config::Config::default();
        if restic::version(&cfg_check).is_none() {
            return; // skip if restic binary not installed in minimal test env
        }

        let src_dir = dir.path().join("source");
        std::fs::create_dir_all(src_dir.join("nested")).unwrap();
        std::fs::write(src_dir.join("hello.txt"), "hello cairn backup\n").unwrap();
        std::fs::write(src_dir.join("nested/data.json"), "{\"ok\":true}\n").unwrap();

        let repo_dir = dir.path().join("repo");
        let mut cfg = config::Config::default();
        let repo = cfg
            .upsert_repo(config::Repo {
                name: "Test Repo".into(),
                kind: "local".into(),
                uri: repo_dir.to_string_lossy().into_owned(),
                ..Default::default()
            })
            .unwrap();
        secrets::save_password(&repo.id, &repo.name, "test-secret-pass").unwrap();

        let pre = restic::test_repo(&cfg, &repo, None);
        assert!(pre.ok && !pre.initialized, "pre-init test: {:?}", pre);

        restic::init_repo(&cfg, &repo, None).unwrap();

        let post = restic::test_repo(&cfg, &repo, None);
        assert!(post.ok && post.initialized, "post-init test: {:?}", post);

        let plan = cfg
            .upsert_plan(config::Plan {
                name: "Sample Plan".into(),
                repo_id: repo.id.clone(),
                paths: vec![src_dir.to_string_lossy().into_owned()],
                retention: config::RetentionPolicy {
                    enabled: true,
                    mode: "count".into(),
                    keep_last: Some(5),
                    ..Default::default()
                },
                ..Default::default()
            })
            .unwrap();
        cfg.save().unwrap();

        let outcome = restic::run_plan(&cfg, &plan, "manual", false, None).unwrap();
        assert_eq!(outcome.status, "success");
        assert!(outcome.snapshot_id.is_some());
        assert!(outcome.files_new >= 2);

        let snaps = restic::refresh_snapshots(&cfg, &repo).unwrap();
        assert_eq!(snaps.len(), 1);
        assert_eq!(snaps[0].plan_id.as_deref(), Some(plan.id.as_str()));

        let nodes = restic::ls_snapshot(
            &cfg,
            &repo,
            &snaps[0].snapshot_id,
            &src_dir.to_string_lossy(),
        )
        .unwrap();
        assert!(nodes.iter().any(|n| n.name == "hello.txt" && n.kind == "file"));
        assert!(nodes.iter().any(|n| n.name == "nested" && n.kind == "dir"));

        let restore_dir = dir.path().join("restored");
        restic::restore_snapshot(&cfg, &repo, &snaps[0].snapshot_id, &restore_dir.to_string_lossy(), &[], "manual").unwrap();
        let restored_hello = restore_dir
            .join(src_dir.strip_prefix("/").unwrap())
            .join("hello.txt");
        assert_eq!(std::fs::read_to_string(restored_hello).unwrap(), "hello cairn backup\n");

        let stats = restic::stats_repo(&cfg, &repo).unwrap();
        assert!(stats.total_size > 0);
        assert_eq!(stats.snapshots_count, 1);

        restic::check_repo(&cfg, &repo, None, "manual").unwrap();
        mount_browse::unmount_all();
    }

    #[test]
    fn btrfs_retention_and_timer_generation() {
        let _g = ENV_LOCK.lock().unwrap();
        let dir = setup_env();
        let mut cfg = config::Config::default();
        let bp = cfg
            .upsert_btrfs_plan(config::BtrfsPlan {
                name: "Home Snapshots".into(),
                source_subvolume: "/home".into(),
                snapshot_dir: "/home/.snapshots".into(),
                keep_last: 2,
                keep_hourly: 0,
                keep_daily: 0,
                keep_weekly: 0,
                keep_monthly: 0,
                ..Default::default()
            })
            .unwrap();
        #[cfg(target_os = "linux")]
        {
            let rep = systemd::sync_timers(&cfg).unwrap();
            assert!(rep.enabled.contains(&"cairn-btrfs-home-snapshots.timer".to_string()));
            assert!(dir.path().join("systemd/cairn-btrfs-home-snapshots.service").exists());
        }
        #[cfg(not(target_os = "linux"))]
        {
            let _ = &dir;
        }

        let snaps = vec![
            btrfs::BtrfsSnapshot {
                plan_id: bp.id.clone(),
                name: "s1".into(),
                path: "/home/.snapshots/s1".into(),
                created_at: "2026-11-27T12:00:00Z".into(),
                read_only: true,
            },
            btrfs::BtrfsSnapshot {
                plan_id: bp.id.clone(),
                name: "s2".into(),
                path: "/home/.snapshots/s2".into(),
                created_at: "2026-11-27T11:00:00Z".into(),
                read_only: true,
            },
            btrfs::BtrfsSnapshot {
                plan_id: bp.id.clone(),
                name: "s3".into(),
                path: "/home/.snapshots/s3".into(),
                created_at: "2026-11-27T10:00:00Z".into(),
                read_only: true,
            },
        ];
        let keep = btrfs::compute_retained_names(&bp, &snaps);
        assert!(keep.contains("s1"));
        assert!(keep.contains("s2"));
        assert!(!keep.contains("s3"));
    }
}
