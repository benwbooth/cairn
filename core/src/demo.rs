//! Demo dataset seeded when `CAIRN_DEMO=1` is set (for headless UI tests
//! and screenshots without touching real backups or cloud drives).

use crate::config::{BtrfsPlan, CheckSchedule, Config, MaintenanceSchedule, Plan, Repo, RetentionPolicy, Schedule};
use crate::db::Db;
use crate::secrets;
use anyhow::Result;

pub fn ensure_demo_setup() -> Result<Config> {
    let mut cfg = Config::load()?;
    if !cfg.repos.is_empty() {
        return Ok(cfg);
    }
    let mut r1 = Repo {
        id: "b2-home".into(),
        name: "Backblaze B2".into(),
        kind: "rclone".into(),
        rclone_remote: "b2-backups".into(),
        rclone_path: "cairn/workstation".into(),
        uri: "rclone:b2-backups:cairn/workstation".into(),
        prune_policy: MaintenanceSchedule {
            enabled: true,
            calendar: "Sun *-*-* 03:30:00".into(),
            max_unused: "5%".into(),
        },
        check_policy: CheckSchedule {
            enabled: true,
            calendar: "Mon *-*-* 04:00:00".into(),
            read_data_subset: "5%".into(),
        },
        ..Default::default()
    };
    r1.normalize();

    let mut r2 = Repo {
        id: "nas-photos".into(),
        name: "Home NAS".into(),
        kind: "rclone".into(),
        rclone_remote: "nas-sftp".into(),
        rclone_path: "backups/photos".into(),
        uri: "rclone:nas-sftp:backups/photos".into(),
        ..Default::default()
    };
    r2.normalize();

    let mut p1 = Plan {
        id: "documents-code".into(),
        name: "Documents & Code".into(),
        repo_id: r1.id.clone(),
        paths: vec!["/home/ben/Documents".into(), "/home/ben/src".into()],
        schedule: Schedule {
            enabled: true,
            preset: "daily".into(),
            time: "02:00".into(),
            persistent: true,
            randomized_delay_sec: 300,
            ..Default::default()
        },
        retention: RetentionPolicy {
            enabled: true,
            mode: "time_bucketed".into(),
            keep_last: Some(5),
            keep_hourly: Some(12),
            keep_daily: Some(14),
            keep_weekly: Some(8),
            keep_monthly: Some(12),
            keep_yearly: Some(2),
            keep_within: None,
            prune_after_forget: false,
        },
        tags: vec!["workstation".into()],
        ..Default::default()
    };
    p1.normalize();

    let mut p2 = Plan {
        id: "photo-library".into(),
        name: "Photo Library".into(),
        repo_id: r2.id.clone(),
        paths: vec!["/home/ben/Pictures".into()],
        schedule: Schedule {
            enabled: true,
            preset: "weekly".into(),
            weekday: "Sun".into(),
            time: "03:00".into(),
            persistent: true,
            randomized_delay_sec: 600,
            ..Default::default()
        },
        tags: vec!["photos".into()],
        ..Default::default()
    };
    p2.normalize();

    let mut bp1 = BtrfsPlan {
        id: "home-hourly".into(),
        name: "Home Snapshots".into(),
        source_subvolume: "/home".into(),
        snapshot_dir: "/home/.snapshots".into(),
        read_only: true,
        use_pkexec: false,
        schedule: Schedule {
            enabled: true,
            preset: "hourly".into(),
            persistent: true,
            randomized_delay_sec: 120,
            ..Default::default()
        },
        keep_last: 5,
        keep_hourly: 24,
        keep_daily: 7,
        keep_weekly: 4,
        keep_monthly: 6,
        ..Default::default()
    };
    bp1.normalize();

    cfg.repos = vec![r1.clone(), r2.clone()];
    cfg.plans = vec![p1.clone(), p2.clone()];
    cfg.btrfs_plans = vec![bp1];
    cfg.save()?;
    let _ = secrets::save_password(&r1.id, &r1.name, "demo-password-1");
    let _ = secrets::save_password(&r2.id, &r2.name, "demo-password-2");

    let db = Db::open()?;
    db.seed_demo_if_empty(&[&r1.id, &r2.id], &[&p1.id, &p2.id])?;
    Ok(cfg)
}
