//! Cairn command-line interface (used both interactively and by systemd --user timers).

use anyhow::{anyhow, bail, Result};
use crate::config::{BtrfsPlan, Config, Plan, Repo, Schedule};
use crate::db::Db;
use crate::{btrfs, hearth, live, rclone, restic, secrets, systemd};
use std::io::{self, Write};

pub const COMMANDS: &[&str] = &[
    "status",
    "repos",
    "repo",
    "plans",
    "plan",
    "btrfs",
    "run",
    "snapshots",
    "ls",
    "restore",
    "forget",
    "prune",
    "check",
    "unlock",
    "timers",
    "rclone",
    "history",
    "restic",
];

pub const USAGE: &str = "\
cairn — Restic & rclone backup manager for Hearth

USAGE:
  cairn                                      Open the Cairn Qt Quick window
  cairn status [--json]                      Overview of repos, plans, active runs & timers
  cairn repos                                List configured repositories
  cairn repo add --name N (--google EMAIL[:P] | --rclone R[:P] | --uri U) [--password PW | --password-file F] [--init]
  cairn repo test|init|stats|remove <id>     Manage a repository
  cairn plans                                List backup plans
  cairn plan add --name N --repo R --path P [--path P...] [--schedule daily|hourly|weekly|monthly|manual] [--time HH:MM]
  cairn plan remove <id>                     Remove a backup plan
  cairn btrfs mounts                         List detected Btrfs subvolumes (Linux)
  cairn btrfs plans                          List Btrfs snapshot plans
  cairn btrfs add --name N --source SUBVOL --dest DIR [--schedule hourly|daily] [--pkexec]
  cairn btrfs snap <plan-id> [--scheduled]   Take a Btrfs snapshot now & apply retention
  cairn btrfs list <plan-id>                 List snapshots for a Btrfs plan
  cairn btrfs restore <plan-id> <snap> --target <dir> [--path <rel>...]
  cairn btrfs delete <plan-id> <snap>        Delete a Btrfs snapshot
  cairn btrfs remove <plan-id>               Remove a Btrfs snapshot plan
  cairn run <plan-id> [--scheduled] [--dry-run] [--json]
                                             Run a backup plan now
  cairn snapshots <repo-id> [--plan ID] [--json]
                                             List snapshots in a repository
  cairn ls <repo-id> <snapshot-id> [path]    Browse files inside a snapshot
  cairn restore <repo-id> <snapshot-id> --target <dir> [--include <path>...]
                                             Restore a snapshot or selected files
  cairn forget <repo-id> [--plan ID | --snapshot ID] [--prune]
                                             Apply retention policy or remove a snapshot
  cairn prune <repo-id> [--scheduled]        Prune unused data in a repository
  cairn check <repo-id> [--scheduled] [--read-data-subset 5%]
                                             Check repository integrity
  cairn unlock <repo-id>                     Remove stale locks from a repository
  cairn timers [list|sync]                   Inspect or sync systemd --user timers
  cairn rclone remotes                       List Hearth / rclone cloud drives
  cairn history [--repo ID] [--plan ID] [--limit N]
                                             Show recent operation history
  cairn restic <repo-id> -- <args...>        Run any restic command with repo credentials

OPTIONS:
  -h, --help                                 Show this help
  --version                                  Print version
  --screenshot <file>                        (Tests) grab window screenshot and exit
";

pub fn run(cmd: &str, args: Vec<String>) -> Result<()> {
    match cmd {
        "status" => cmd_status(&args),
        "repos" => cmd_repos(),
        "repo" => cmd_repo(&args),
        "plans" => cmd_plans(),
        "plan" => cmd_plan(&args),
        "btrfs" => cmd_btrfs(&args),
        "run" => cmd_run(&args),
        "snapshots" => cmd_snapshots(&args),
        "ls" => cmd_ls(&args),
        "restore" => cmd_restore(&args),
        "forget" => cmd_forget(&args),
        "prune" => cmd_prune(&args),
        "check" => cmd_check(&args),
        "unlock" => cmd_unlock(&args),
        "timers" => cmd_timers(&args),
        "rclone" => cmd_rclone(&args),
        "history" => cmd_history(&args),
        "restic" => cmd_restic(&args),
        _ => bail!("unknown command '{cmd}'"),
    }
}

fn has_flag(args: &[String], flag: &str) -> bool {
    args.iter().any(|a| a == flag)
}

fn flag_val(args: &[String], flag: &str) -> Option<String> {
    args.windows(2)
        .find(|w| w[0] == flag)
        .map(|w| w[1].clone())
}

fn flag_vals(args: &[String], flag: &str) -> Vec<String> {
    args.windows(2)
        .filter(|w| w[0] == flag)
        .map(|w| w[1].clone())
        .collect()
}

fn cmd_status(args: &[String]) -> Result<()> {
    if has_flag(args, "--json") {
        let state = crate::full_state_json()?;
        println!("{}", serde_json::to_string_pretty(&state)?);
        return Ok(());
    }
    let cfg = Config::load()?;
    let db = Db::open()?;
    let active = live::list_live();
    let timers = systemd::list_timer_statuses(&cfg);

    println!(
        "Cairn {}  (restic: {}, rclone: {})",
        env!("CARGO_PKG_VERSION"),
        restic::version(&cfg).unwrap_or_else(|| "not found".into()),
        rclone::version(&cfg.settings.rclone_binary).unwrap_or_else(|| "not found".into()),
    );
    println!();
    println!("Repositories ({}):", cfg.repos.len());
    if cfg.repos.is_empty() {
        println!("  (none configured — run `cairn` or `cairn repo add`)");
    } else {
        for r in &cfg.repos {
            let st = db.get_repo_stats(&r.id)?;
            let size_s = st
                .map(|s| format!("  [{} · {} snapshots]", rclone::human_bytes(s.total_size), s.snapshots_count))
                .unwrap_or_default();
            println!("  {:18} {:8} {}{}", r.id, r.kind, r.uri, size_s);
        }
    }
    println!();
    println!("Backup Plans ({}):", cfg.plans.len());
    if cfg.plans.is_empty() {
        println!("  (none configured)");
    } else {
        for p in &cfg.plans {
            let last = db.last_plan_backup(&p.id)?;
            let last_s = match last {
                Some(op) => format!("last: {}", op.status),
                None => "never run".into(),
            };
            let next_s = timers
                .iter()
                .find(|t| t.kind == "plan" && t.target_id == p.id && !t.next_run.is_empty())
                .map(|t| format!(", next: {}", t.next_run))
                .unwrap_or_default();
            println!(
                "  {:18} -> {:14} {:20} ({}{})",
                p.id,
                p.repo_id,
                p.schedule.human_summary(),
                last_s,
                next_s
            );
        }
    }
    if !active.is_empty() {
        println!();
        println!("Active Operations ({}):", active.len());
        for op in active {
            println!(
                "  #{} [{}] {} {:.0}% {}",
                op.op_id,
                op.kind,
                op.plan_id.as_deref().unwrap_or(&op.repo_id),
                op.percent_done * 100.0,
                op.phase
            );
        }
    }
    Ok(())
}

fn cmd_repos() -> Result<()> {
    let cfg = Config::load()?;
    for r in &cfg.repos {
        println!("{}\t{}\t{}\t{}", r.id, r.name, r.kind, r.uri);
    }
    Ok(())
}

fn cmd_repo(args: &[String]) -> Result<()> {
    let Some(sub) = args.first().map(String::as_str) else {
        bail!("usage: cairn repo add|test|init|stats|remove ...");
    };
    let rest = &args[1..];
    match sub {
        "add" => {
            let name = flag_val(rest, "--name").ok_or_else(|| anyhow!("--name is required"))?;
            let mut repo = Repo {
                name,
                ..Default::default()
            };
            if let Some(gg) = flag_val(rest, "--google") {
                let mut parts = gg.splitn(2, ':');
                let target = parts.next().unwrap_or("").trim();
                let path = parts.next().unwrap_or("Backups/cairn").to_string();
                let ov = hearth::overview();
                let acc = ov
                    .google_accounts
                    .into_iter()
                    .find(|a| a.id == target || a.email.eq_ignore_ascii_case(target))
                    .ok_or_else(|| anyhow!("No Hearth Google account matching '{target}' found."))?;
                repo.kind = "hearth_google".into();
                repo.hearth_account_id = acc.id;
                repo.hearth_email = acc.email;
                repo.rclone_path = path;
            } else if let Some(rc) = flag_val(rest, "--rclone") {
                repo.kind = "rclone".into();
                let mut parts = rc.splitn(2, ':');
                repo.rclone_remote = parts.next().unwrap_or("").to_string();
                repo.rclone_path = parts.next().unwrap_or("Backups/cairn").to_string();
            } else if let Some(uri) = flag_val(rest, "--uri") {
                repo.kind = if uri.starts_with('/') || uri.starts_with('.') {
                    "local".into()
                } else if uri.starts_with("sftp:") {
                    "sftp".into()
                } else if uri.starts_with("rest:") {
                    "rest".into()
                } else if uri.starts_with("s3:") {
                    "s3".into()
                } else if uri.starts_with("b2:") {
                    "b2".into()
                } else {
                    "custom".into()
                };
                repo.uri = uri;
            } else {
                bail!("Provide --rclone <remote>:<path> or --uri <restic-uri>");
            }
            if let Some(pf) = flag_val(rest, "--password-file") {
                repo.password_source = "file".into();
                repo.password_file = pf;
            }
            let mut cfg = Config::load()?;
            let saved = cfg.upsert_repo(repo)?;
            if let Some(pw) = flag_val(rest, "--password") {
                secrets::save_password(&saved.id, &saved.name, &pw)?;
            } else if saved.password_source == "keyring" {
                let pw = secrets::generate_password();
                secrets::save_password(&saved.id, &saved.name, &pw)?;
                println!("Generated repository password (save a recovery copy!): {pw}");
            }
            cfg.save()?;
            if has_flag(rest, "--init") {
                restic::init_repo(&cfg, &saved, None)?;
                println!("Initialized restic repository '{}'.", saved.id);
            }
            println!("Saved repository '{}' ({}).", saved.id, saved.uri);
            Ok(())
        }
        "test" => {
            let id = rest.first().ok_or_else(|| anyhow!("Specify repository id"))?;
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository '{id}' not found"))?;
            let r = restic::test_repo(&cfg, repo, None);
            if !r.remote_info.is_empty() {
                println!("Remote: {}", r.remote_info);
            }
            println!("{}", r.message);
            if !r.ok {
                std::process::exit(1);
            }
            Ok(())
        }
        "init" => {
            let id = rest.first().ok_or_else(|| anyhow!("Specify repository id"))?;
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository '{id}' not found"))?;
            restic::init_repo(&cfg, repo, None)?;
            println!("Repository '{}' initialized.", repo.id);
            Ok(())
        }
        "stats" => {
            let id = rest.first().ok_or_else(|| anyhow!("Specify repository id"))?;
            let cfg = Config::load()?;
            let repo = cfg.repo(id).ok_or_else(|| anyhow!("Repository '{id}' not found"))?;
            let st = restic::stats_repo(&cfg, repo)?;
            println!(
                "Repository '{}': {} stored ({} uncompressed across {} snapshots, {} files)",
                repo.id,
                rclone::human_bytes(st.total_size),
                rclone::human_bytes(st.raw_size),
                st.snapshots_count,
                st.total_file_count
            );
            Ok(())
        }
        "remove" => {
            let id = rest.first().ok_or_else(|| anyhow!("Specify repository id"))?;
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
            println!("Removed repository '{id}' from Cairn (remote data untouched).");
            Ok(())
        }
        _ => bail!("unknown repo subcommand '{sub}'"),
    }
}

fn cmd_plans() -> Result<()> {
    let cfg = Config::load()?;
    for p in &cfg.plans {
        println!(
            "{}\t{}\t{}\t{}\t{}",
            p.id,
            p.name,
            p.repo_id,
            p.schedule.human_summary(),
            p.paths.join(",")
        );
    }
    Ok(())
}

fn cmd_plan(args: &[String]) -> Result<()> {
    let Some(sub) = args.first().map(String::as_str) else {
        bail!("usage: cairn plan add|remove ...");
    };
    let rest = &args[1..];
    match sub {
        "add" => {
            let name = flag_val(rest, "--name").ok_or_else(|| anyhow!("--name is required"))?;
            let repo_id = flag_val(rest, "--repo").ok_or_else(|| anyhow!("--repo is required"))?;
            let paths = flag_vals(rest, "--path");
            if paths.is_empty() {
                bail!("Provide at least one --path <dir>");
            }
            let preset = flag_val(rest, "--schedule").unwrap_or_else(|| "daily".into());
            let time = flag_val(rest, "--time").unwrap_or_else(|| "02:00".into());
            let tags = flag_vals(rest, "--tag");
            let mut cfg = Config::load()?;
            let plan = cfg.upsert_plan(Plan {
                name,
                repo_id,
                paths,
                tags,
                schedule: Schedule {
                    enabled: preset != "manual",
                    preset,
                    time,
                    ..Default::default()
                },
                ..Default::default()
            })?;
            cfg.save()?;
            if cfg.settings.systemd_auto_sync {
                let rep = systemd::sync_timers(&cfg)?;
                if !rep.warnings.is_empty() {
                    eprintln!("systemd warnings: {}", rep.warnings.join("; "));
                }
            }
            println!("Saved backup plan '{}' ({}).", plan.id, plan.schedule.human_summary());
            Ok(())
        }
        "remove" => {
            let id = rest.first().ok_or_else(|| anyhow!("Specify plan id"))?;
            let mut cfg = Config::load()?;
            cfg.remove_plan(id)?;
            cfg.save()?;
            if cfg.settings.systemd_auto_sync {
                let _ = systemd::sync_timers(&cfg);
            }
            println!("Removed backup plan '{id}'.");
            Ok(())
        }
        _ => bail!("unknown plan subcommand '{sub}'"),
    }
}

fn cmd_run(args: &[String]) -> Result<()> {
    let scheduled = has_flag(args, "--scheduled");
    let dry_run = has_flag(args, "--dry-run");
    let as_json = has_flag(args, "--json");
    let plan_id = args
        .iter()
        .find(|a| !a.starts_with('-'))
        .ok_or_else(|| anyhow!("usage: cairn run <plan-id> [--scheduled] [--dry-run]"))?;
    let cfg = Config::load()?;
    let plan = cfg
        .plan(plan_id)
        .ok_or_else(|| anyhow!("Backup plan '{plan_id}' not found"))?;
    let trigger = if scheduled { "scheduled" } else { "cli" };

    let cb = |op: &live::LiveOp| {
        if !as_json && !scheduled {
            let _ = write!(
                io::stderr(),
                "\r{:5.1}%  {}/{} files  {}  {}",
                op.percent_done * 100.0,
                op.files_done,
                op.total_files,
                rclone::human_bytes(op.bytes_done),
                op.current_file
            );
            let _ = io::stderr().flush();
        }
    };
    let outcome = restic::run_plan(&cfg, plan, trigger, dry_run, Some(&cb))?;
    if !as_json && !scheduled {
        eprintln!();
    }
    if as_json {
        println!("{}", serde_json::to_string_pretty(&outcome)?);
    } else if dry_run {
        println!(
            "Dry run of plan '{}' finished [{}]: nothing saved ({} new, {} changed, {} would be added)",
            plan.id,
            outcome.status,
            outcome.files_new,
            outcome.files_changed,
            rclone::human_bytes(outcome.bytes_added)
        );
    } else {
        println!(
            "Plan '{}' finished [{}]: snapshot {} ({} new, {} changed, {} added)",
            plan.id,
            outcome.status,
            outcome.snapshot_id.as_deref().unwrap_or("-"),
            outcome.files_new,
            outcome.files_changed,
            rclone::human_bytes(outcome.bytes_added)
        );
    }
    if outcome.status == "error" {
        bail!("{}", outcome.error);
    }
    Ok(())
}

fn cmd_snapshots(args: &[String]) -> Result<()> {
    let repo_id = args
        .iter()
        .find(|a| !a.starts_with('-'))
        .ok_or_else(|| anyhow!("usage: cairn snapshots <repo-id> [--plan ID] [--json]"))?;
    let plan_filter = flag_val(args, "--plan");
    let cfg = Config::load()?;
    let repo = cfg
        .repo(repo_id)
        .ok_or_else(|| anyhow!("Repository '{repo_id}' not found"))?;
    let mut snaps = restic::refresh_snapshots(&cfg, repo)?;
    if let Some(pid) = plan_filter {
        snaps.retain(|s| s.plan_id.as_deref() == Some(pid.as_str()));
    }
    if has_flag(args, "--json") {
        println!("{}", serde_json::to_string_pretty(&snaps)?);
        return Ok(());
    }
    for s in snaps {
        println!(
            "{}\t{}\t{}\t{}",
            s.short_id,
            s.time,
            s.plan_id.as_deref().unwrap_or("-"),
            s.paths.join(", ")
        );
    }
    Ok(())
}

fn cmd_ls(args: &[String]) -> Result<()> {
    if args.len() < 2 {
        bail!("usage: cairn ls <repo-id> <snapshot-id> [path]");
    }
    let cfg = Config::load()?;
    let repo = cfg
        .repo(&args[0])
        .ok_or_else(|| anyhow!("Repository '{}' not found", args[0]))?;
    let dir = args.get(2).map(String::as_str).unwrap_or("/");
    let nodes = restic::ls_snapshot(&cfg, repo, &args[1], dir)?;
    for n in nodes {
        let kind = if n.kind == "dir" { "DIR " } else { "FILE" };
        println!("{kind}\t{:>10}\t{}", rclone::human_bytes(n.size), n.path);
    }
    Ok(())
}

fn cmd_restore(args: &[String]) -> Result<()> {
    if args.len() < 2 {
        bail!("usage: cairn restore <repo-id> <snapshot-id> --target <dir> [--include <path>...]");
    }
    let target = flag_val(args, "--target").ok_or_else(|| anyhow!("--target <dir> is required"))?;
    let includes = flag_vals(args, "--include");
    let cfg = Config::load()?;
    let repo = cfg
        .repo(&args[0])
        .ok_or_else(|| anyhow!("Repository '{}' not found", args[0]))?;
    restic::restore_snapshot(&cfg, repo, &args[1], &target, &includes, "cli")?;
    println!("Restored snapshot {} to {target}.", args[1]);
    Ok(())
}

fn cmd_forget(args: &[String]) -> Result<()> {
    let repo_id = args
        .iter()
        .find(|a| !a.starts_with('-'))
        .ok_or_else(|| anyhow!("usage: cairn forget <repo-id> [--plan ID | --snapshot ID] [--prune]"))?;
    let cfg = Config::load()?;
    let repo = cfg
        .repo(repo_id)
        .ok_or_else(|| anyhow!("Repository '{repo_id}' not found"))?;
    let prune = has_flag(args, "--prune");
    if let Some(snap_id) = flag_val(args, "--snapshot") {
        restic::forget_snapshot(&cfg, repo, &snap_id, prune)?;
        println!("Forgot snapshot {snap_id}.");
    } else if let Some(plan_id) = flag_val(args, "--plan") {
        let mut plan = cfg
            .plan(&plan_id)
            .ok_or_else(|| anyhow!("Plan '{plan_id}' not found"))?
            .clone();
        if prune {
            plan.retention.prune_after_forget = true;
        }
        restic::forget_plan(&cfg, repo, &plan, "cli")?;
        println!("Applied retention policy for plan '{plan_id}'.");
    } else {
        bail!("Specify --plan <id> or --snapshot <id>");
    }
    Ok(())
}

fn cmd_prune(args: &[String]) -> Result<()> {
    let scheduled = has_flag(args, "--scheduled");
    let repo_id = args
        .iter()
        .find(|a| !a.starts_with('-'))
        .ok_or_else(|| anyhow!("usage: cairn prune <repo-id> [--scheduled]"))?;
    let cfg = Config::load()?;
    let repo = cfg
        .repo(repo_id)
        .ok_or_else(|| anyhow!("Repository '{repo_id}' not found"))?;
    restic::prune_repo(&cfg, repo, if scheduled { "scheduled" } else { "cli" })?;
    println!("Pruned repository '{}'.", repo.id);
    Ok(())
}

fn cmd_check(args: &[String]) -> Result<()> {
    let scheduled = has_flag(args, "--scheduled");
    let subset = flag_val(args, "--read-data-subset");
    let repo_id = args
        .iter()
        .find(|a| !a.starts_with('-'))
        .ok_or_else(|| anyhow!("usage: cairn check <repo-id> [--scheduled] [--read-data-subset 5%]"))?;
    let cfg = Config::load()?;
    let repo = cfg
        .repo(repo_id)
        .ok_or_else(|| anyhow!("Repository '{repo_id}' not found"))?;
    restic::check_repo(
        &cfg,
        repo,
        subset.as_deref(),
        if scheduled { "scheduled" } else { "cli" },
    )?;
    println!("Repository '{}' passed integrity check.", repo.id);
    Ok(())
}

fn cmd_unlock(args: &[String]) -> Result<()> {
    let repo_id = args
        .first()
        .ok_or_else(|| anyhow!("usage: cairn unlock <repo-id>"))?;
    let cfg = Config::load()?;
    let repo = cfg
        .repo(repo_id)
        .ok_or_else(|| anyhow!("Repository '{repo_id}' not found"))?;
    restic::unlock_repo(&cfg, repo, "cli")?;
    println!("Unlocked repository '{}'.", repo.id);
    Ok(())
}

fn cmd_timers(args: &[String]) -> Result<()> {
    let cfg = Config::load()?;
    if args.first().map(String::as_str) == Some("sync") {
        let rep = systemd::sync_timers(&cfg)?;
        println!(
            "Synced {}: {} enabled, {} removed.",
            systemd::scheduler_backend_name(),
            rep.enabled.len(),
            rep.removed.len()
        );
        for w in rep.warnings {
            eprintln!("warning: {w}");
        }
        return Ok(());
    }
    let timers = systemd::list_timer_statuses(&cfg);
    if timers.is_empty() {
        println!("No scheduled timers.");
        return Ok(());
    }
    for t in timers {
        println!(
            "{:32} {:8} {:22} next: {}",
            t.unit,
            if t.active { "active" } else if t.enabled { "enabled" } else { "off" },
            t.summary,
            if t.next_run.is_empty() { "-" } else { &t.next_run }
        );
    }
    Ok(())
}

fn cmd_rclone(args: &[String]) -> Result<()> {
    if args.first().map(String::as_str) != Some("remotes") && !args.is_empty() {
        bail!("usage: cairn rclone remotes");
    }
    let cfg = Config::load()?;
    let ov = rclone::list_remotes(&cfg.settings.rclone_binary);
    if !ov.available {
        bail!("rclone is not installed or not on PATH.");
    }
    for r in ov.remotes {
        println!("{}\t{}\t{}", r.name, r.title, r.summary);
    }
    Ok(())
}

fn cmd_history(args: &[String]) -> Result<()> {
    if args.first().map(String::as_str) == Some("clear") {
        let db = Db::open()?;
        if has_flag(args, "--errors") {
            let n = db.clear_errors()?;
            println!("Cleared {n} error/warning entries.");
        } else {
            let n = db.clear_operations()?;
            println!("Cleared {n} history entries.");
        }
        return Ok(());
    }
    let repo = flag_val(args, "--repo");
    let plan = flag_val(args, "--plan");
    let limit = flag_val(args, "--limit")
        .and_then(|s| s.parse::<usize>().ok())
        .unwrap_or(25);
    let db = Db::open()?;
    let ops = db.list_operations(repo.as_deref(), plan.as_deref(), limit)?;
    for op in ops {
        let dt = chrono::DateTime::from_timestamp_millis(op.started_at)
            .map(|d| d.with_timezone(&chrono::Local).format("%Y-%m-%d %H:%M").to_string())
            .unwrap_or_default();
        println!(
            "#{:<4} {}  {:8} {:8} {:16} {}",
            op.id,
            dt,
            op.kind,
            op.status,
            op.plan_id.as_deref().unwrap_or(&op.repo_id),
            if !op.error_message.is_empty() {
                op.error_message
            } else if op.bytes_added > 0 {
                format!("+{}", rclone::human_bytes(op.bytes_added))
            } else {
                op.snapshot_id.unwrap_or_default()
            }
        );
    }
    Ok(())
}

fn cmd_restic(args: &[String]) -> Result<()> {
    let repo_id = args
        .first()
        .ok_or_else(|| anyhow!("usage: cairn restic <repo-id> -- <restic-args...>"))?;
    let cfg = Config::load()?;
    let repo = cfg
        .repo(repo_id)
        .ok_or_else(|| anyhow!("Repository '{repo_id}' not found"))?;
    let mut rest: Vec<String> = args[1..].to_vec();
    if rest.first().map(String::as_str) == Some("--") {
        rest.remove(0);
    }
    let (code, output) = restic::raw_command(&cfg, repo, &rest)?;
    if !output.is_empty() {
        println!("{output}");
    }
    if code != 0 {
        std::process::exit(code);
    }
    Ok(())
}

fn cmd_btrfs(args: &[String]) -> Result<()> {
    let Some(sub) = args.first().map(String::as_str) else {
        bail!("usage: cairn btrfs mounts|plans|add|snap|list|restore|delete|remove ...");
    };
    let rest = &args[1..];
    match sub {
        "mounts" => {
            let ov = btrfs::overview();
            if !ov.available {
                println!("No mounted Btrfs filesystems detected (or btrfs-progs not installed).");
                return Ok(());
            }
            for m in ov.mounts {
                println!("{}\t{}\t{}", m.mount_point, m.subvol, m.device);
            }
            Ok(())
        }
        "plans" => {
            let cfg = Config::load()?;
            for p in &cfg.btrfs_plans {
                println!(
                    "{}\t{}\t{}\t{}\t{}",
                    p.id,
                    p.name,
                    p.source_subvolume,
                    p.snapshot_dir,
                    p.schedule.human_summary()
                );
            }
            Ok(())
        }
        "add" => {
            let name = flag_val(rest, "--name").ok_or_else(|| anyhow!("--name is required"))?;
            let source = flag_val(rest, "--source").ok_or_else(|| anyhow!("--source is required"))?;
            let dest = flag_val(rest, "--dest").ok_or_else(|| anyhow!("--dest is required"))?;
            let preset = flag_val(rest, "--schedule").unwrap_or_else(|| "hourly".into());
            let time = flag_val(rest, "--time").unwrap_or_else(|| "00:00".into());
            let mut cfg = Config::load()?;
            let saved = cfg.upsert_btrfs_plan(BtrfsPlan {
                name,
                source_subvolume: source,
                snapshot_dir: dest,
                read_only: !has_flag(rest, "--writable"),
                use_pkexec: has_flag(rest, "--pkexec"),
                schedule: Schedule {
                    enabled: preset != "manual",
                    preset,
                    time,
                    ..Default::default()
                },
                ..Default::default()
            })?;
            cfg.save()?;
            if cfg.settings.systemd_auto_sync {
                let _ = systemd::sync_timers(&cfg);
            }
            println!(
                "Saved Btrfs snapshot plan '{}' ({}).",
                saved.id,
                saved.schedule.human_summary()
            );
            Ok(())
        }
        "snap" => {
            let scheduled = has_flag(rest, "--scheduled");
            let id = rest
                .iter()
                .find(|a| !a.starts_with('-'))
                .ok_or_else(|| anyhow!("usage: cairn btrfs snap <plan-id> [--scheduled]"))?;
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, id)?;
            let snap = btrfs::take_snapshot(&cfg, plan, if scheduled { "scheduled" } else { "cli" })?;
            println!("Created Btrfs snapshot '{}' at {}.", snap.name, snap.path);
            Ok(())
        }
        "list" => {
            let id = rest.first().ok_or_else(|| anyhow!("usage: cairn btrfs list <plan-id>"))?;
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, id)?;
            for s in btrfs::list_snapshots(plan) {
                println!("{}\t{}\t{}", s.name, s.created_at, s.path);
            }
            Ok(())
        }
        "restore" => {
            if rest.len() < 2 {
                bail!("usage: cairn btrfs restore <plan-id> <snapshot-name> --target <dir> [--path <rel>...]");
            }
            let target = flag_val(rest, "--target").ok_or_else(|| anyhow!("--target <dir> is required"))?;
            let paths = flag_vals(rest, "--path");
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, &rest[0])?;
            btrfs::restore_files(plan, &rest[1], &target, &paths)?;
            println!("Restored Btrfs snapshot '{}' into {target}.", rest[1]);
            Ok(())
        }
        "delete" => {
            if rest.len() < 2 {
                bail!("usage: cairn btrfs delete <plan-id> <snapshot-name>");
            }
            let cfg = Config::load()?;
            let plan = btrfs::find_plan(&cfg, &rest[0])?;
            btrfs::delete_snapshot(plan, &rest[1])?;
            println!("Deleted Btrfs snapshot '{}'.", rest[1]);
            Ok(())
        }
        "remove" => {
            let id = rest.first().ok_or_else(|| anyhow!("usage: cairn btrfs remove <plan-id>"))?;
            let mut cfg = Config::load()?;
            cfg.remove_btrfs_plan(id)?;
            cfg.save()?;
            if cfg.settings.systemd_auto_sync {
                let _ = systemd::sync_timers(&cfg);
            }
            println!("Removed Btrfs snapshot plan '{id}'.");
            Ok(())
        }
        _ => bail!("unknown btrfs subcommand '{sub}'"),
    }
}
