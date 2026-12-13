#include "ben_common.hpp"

ben::String cli__VERSION() {
  BEN_TRACE_FN("cli__VERSION", "src/cli.ben", 19);
  BEN_TRACE_LINE(19);
  return ben::String("0.1.0");
}

bool cli__is_command(const ben::String& cmd) {
  BEN_TRACE_FN("cli__is_command", "src/cli.ben", 21);
  BEN_TRACE_LINE(22);
  { auto __ben_iter = ben::make_arr_or_tup(ben::String("status"), ben::String("repos"), ben::String("repo"), ben::String("plans"), ben::String("plan"), ben::String("btrfs"), ben::String("run"), ben::String("snapshots"), ben::String("ls"), ben::String("restore"), ben::String("forget"), ben::String("prune"), ben::String("check"), ben::String("unlock"), ben::String("timers"), ben::String("rclone"), ben::String("history"), ben::String("restic"));
  for (const auto& c : __ben_iter) {
    if ((c == cmd)) {
      return true;
    }
  } }
  BEN_TRACE_LINE(29);
  return false;
}

ben::String cli__usage_text() {
  BEN_TRACE_FN("cli__usage_text", "src/cli.ben", 31);
  BEN_TRACE_LINE(32);
  return ben::String("cairn — Restic & rclone backup manager for Hearth\n\nUSAGE:\n  cairn                                      Open the Cairn GUI window\n  cairn status [--json]                      Overview of repos, plans, active runs & timers\n  cairn repos                                List configured repositories\n  cairn repo add --name N (--rclone R[:P] | --uri U) [--password PW | --password-file F] [--init]\n  cairn repo test|init|stats|remove <id>     Manage a repository\n  cairn plans                                List backup plans\n  cairn plan add --name N --repo R --path P [--path P...] [--schedule daily|hourly|weekly|monthly|manual] [--time HH:MM]\n  cairn plan remove <id>                     Remove a backup plan\n  cairn btrfs mounts                         List detected Btrfs subvolumes (Linux)\n  cairn btrfs plans                          List Btrfs snapshot plans\n  cairn btrfs add --name N --source SUBVOL --dest DIR [--schedule hourly|daily] [--pkexec]\n  cairn btrfs snap <plan-id> [--scheduled]   Take a Btrfs snapshot now & apply retention\n  cairn btrfs list <plan-id>                 List snapshots for a Btrfs plan\n  cairn btrfs restore <plan-id> <snap> --target <dir> [--path <rel>...]\n  cairn btrfs delete <plan-id> <snap>        Delete a Btrfs snapshot\n  cairn btrfs remove <plan-id>               Remove a Btrfs snapshot plan\n  cairn run <plan-id> [--scheduled] [--dry-run] [--json]\n                                             Run a backup plan now\n  cairn snapshots <repo-id> [--plan ID] [--json]\n                                             List snapshots in a repository\n  cairn ls <repo-id> <snapshot-id> [path]    Browse files inside a snapshot\n  cairn restore <repo-id> <snapshot-id> --target <dir> [--include <path>...]\n                                             Restore a snapshot or selected files\n  cairn forget <repo-id> [--plan ID | --snapshot ID] [--prune]\n                                             Apply retention policy or remove a snapshot\n  cairn prune <repo-id> [--scheduled]        Prune unused data in a repository\n  cairn check <repo-id> [--scheduled] [--read-data-subset 5%]\n                                             Check repository integrity\n  cairn unlock <repo-id>                     Remove stale locks from a repository\n  cairn timers [list|sync]                   Inspect or sync systemd --user timers\n  cairn rclone remotes                       List Hearth / rclone cloud drives\n  cairn history [--repo ID] [--plan ID] [--limit N]\n                                             Show recent operation history\n  cairn restic <repo-id> -- <args...>        Run any restic command with repo credentials\n\nOPTIONS:\n  -h, --help                                 Show this help\n  --version                                  Print version\n  --screenshot <file>                        (Tests) grab window screenshot and exit");
}

bool cli___has_flag(const ben::Array<ben::String>& args, const ben::String& flag) {
  BEN_TRACE_FN("cli___has_flag", "src/cli.ben", 34);
  BEN_TRACE_LINE(35);
  { auto __ben_iter = args;
  for (const auto& a : __ben_iter) {
    if ((a == flag)) {
      return true;
    }
  } }
  BEN_TRACE_LINE(38);
  return false;
}

ben::String cli___flag_val(const ben::Array<ben::String>& args, const ben::String& flag) {
  BEN_TRACE_FN("cli___flag_val", "src/cli.ben", 40);
  BEN_TRACE_LINE(41);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(42);
  while (((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args))) {
    if ((args[i] == flag)) {
      return args[(i + static_cast<int64_t>(1LL))];
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(46);
  return ben::String("");
}

ben::Array<ben::String> cli___flag_vals(const ben::Array<ben::String>& args, const ben::String& flag) {
  BEN_TRACE_FN("cli___flag_vals", "src/cli.ben", 48);
  BEN_TRACE_LINE(49);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(50);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(51);
  while (((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args))) {
    if ((args[i] == flag)) {
      out.push_back(args[(i + static_cast<int64_t>(1LL))]);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(55);
  return out;
}

ben::String cli___first_pos(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___first_pos", "src/cli.ben", 57);
  BEN_TRACE_LINE(58);
  { auto __ben_iter = args;
  for (const auto& a : __ben_iter) {
    if ((!ben::str_starts_with(a, ben::String("-")))) {
      return a;
    }
  } }
  BEN_TRACE_LINE(61);
  return ben::String("");
}

ben::Array<ben::String> cli___pos_args(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___pos_args", "src/cli.ben", 63);
  BEN_TRACE_LINE(64);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(65);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(66);
  while ((i < __ben_field_or_len(args))) {
    auto a = args[i];
    if (((((((((((((((((((a == ben::String("--target")) || (a == ben::String("--plan"))) || (a == ben::String("--repo"))) || (a == ben::String("--limit"))) || (a == ben::String("--snapshot"))) || (a == ben::String("--read-data-subset"))) || (a == ben::String("--name"))) || (a == ben::String("--uri"))) || (a == ben::String("--rclone"))) || (a == ben::String("--password"))) || (a == ben::String("--password-file"))) || (a == ben::String("--path"))) || (a == ben::String("--schedule"))) || (a == ben::String("--time"))) || (a == ben::String("--tag"))) || (a == ben::String("--include"))) || (a == ben::String("--source"))) || (a == ben::String("--dest")))) {
      i += static_cast<int64_t>(2LL);
      continue;
    }
    if ((!ben::str_starts_with(a, ben::String("-")))) {
      out.push_back(a);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(74);
  return out;
}

int64_t cli___cmd_status(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_status", "src/cli.ben", 76);
  BEN_TRACE_LINE(77);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(78);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(79);
  auto active = core_live__list_live();
  BEN_TRACE_LINE(80);
  auto timers = core_systemd__list_timer_statuses(cfg);
  BEN_TRACE_LINE(81);
  auto rver = core_restic__restic_version(cfg);
  BEN_TRACE_LINE(82);
  auto rc = core_rclone__list_remotes(cfg.settings.rclone_binary);
  BEN_TRACE_LINE(83);
  if (cli___has_flag(args, ben::String("--json"))) {
    ben::Array<ben::String> repos_j;
    { auto __ben_iter = cfg.repos;
    for (const auto& r : __ben_iter) {
      auto st = core_db__get_repo_stats(db, r.id);
      auto snaps = core_db__list_cached_snapshots(db, r.id, ben::String(""));
      int64_t size_b = static_cast<int64_t>(0LL);
      if (st.is_some()) {
        size_b = st.unwrap().total_size;
      }
      repos_j.push_back(json__obj(ben::make_arr_or_tup(json__kv(ben::String("id"), r.id), json__kv(ben::String("name"), r.name), json__kv(ben::String("kind"), r.kind), json__kv(ben::String("uri"), r.uri), json__kv_bool(ben::String("has_password"), core_secrets__has_password(r)), json__kv_int(ben::String("total_size"), size_b), json__kv_int(ben::String("snapshots_count"), __ben_field_or_len(snaps)))));
    } }
    ben::Array<ben::String> plans_j;
    { auto __ben_iter = cfg.plans;
    for (const auto& p : __ben_iter) {
      plans_j.push_back(json__obj(ben::make_arr_or_tup(json__kv(ben::String("id"), p.id), json__kv(ben::String("name"), p.name), json__kv(ben::String("repo_id"), p.repo_id), json__kv(ben::String("schedule_summary"), core_config__schedule_human_summary(p.schedule)), json__kv(ben::String("retention_summary"), core_config__retention_human_summary(p.retention)))));
    } }
    ben::Array<ben::String> timers_j;
    { auto __ben_iter = timers;
    for (const auto& t : __ben_iter) {
      timers_j.push_back(json__obj(ben::make_arr_or_tup(json__kv(ben::String("unit"), t.unit), json__kv(ben::String("kind"), t.kind), json__kv(ben::String("target_id"), t.target_id), json__kv(ben::String("calendar"), t.calendar), json__kv_bool(ben::String("enabled"), t.enabled), json__kv_bool(ben::String("active"), t.active))));
    } }
    ben::Array<ben::String> ops_j;
    { auto __ben_iter = core_db__list_operations(db, ben::String(""), ben::String(""), static_cast<int64_t>(50LL));
    for (const auto& op : __ben_iter) {
      ops_j.push_back(json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("id"), op.id), json__kv(ben::String("kind"), op.kind), json__kv(ben::String("repo_id"), op.repo_id), json__kv(ben::String("plan_id"), op.plan_id), json__kv(ben::String("status"), ben::RsValue::field_or_status(op)), json__kv_int(ben::String("started_at"), op.started_at))));
    } }
    sqlite__close(db);
    auto out_j = json__obj(ben::make_arr_or_tup(json__kv(ben::String("version"), cli__VERSION()), json__kv_bool(ben::String("restic_available"), (!rver.empty())), json__kv(ben::String("restic_version"), rver), (ben::to_str(json__quote(ben::String("repos"))) + ben::String(":") + ben::to_str(json__arr(repos_j))), (ben::to_str(json__quote(ben::String("plans"))) + ben::String(":") + ben::to_str(json__arr(plans_j))), (ben::to_str(json__quote(ben::String("timers"))) + ben::String(":") + ben::to_str(json__arr(timers_j))), (ben::to_str(json__quote(ben::String("operations"))) + ben::String(":") + ben::to_str(json__arr(ops_j))), json__kv(ben::String("scheduler_backend"), core_systemd__scheduler_backend_name())));
    ben::print(out_j);
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(143);
  auto r_disp = ben::move(rver);
  BEN_TRACE_LINE(144);
  if (r_disp.empty()) {
    r_disp = ben::String("not found");
  }
  BEN_TRACE_LINE(146);
  auto rc_disp = rc.version;
  BEN_TRACE_LINE(147);
  if (rc_disp.empty()) {
    rc_disp = ben::String("not found");
  }
  BEN_TRACE_LINE(149);
  ben::print((ben::String("Cairn ") + ben::to_str(cli__VERSION()) + ben::String("  (restic: ") + ben::to_str(r_disp) + ben::String(", rclone: ") + ben::to_str(rc_disp) + ben::String(")")));
  BEN_TRACE_LINE(150);
  ben::print(ben::String(""));
  BEN_TRACE_LINE(151);
  ben::print((ben::String("Repositories (") + ben::to_str(__ben_field_or_len(cfg.repos)) + ben::String("):")));
  BEN_TRACE_LINE(152);
  if (cfg.repos.empty()) {
    ben::print(ben::String("  (none configured — run `cairn` or `cairn repo add`)"));
  } else {
    { auto __ben_iter = cfg.repos;
    for (const auto& r : __ben_iter) {
      auto st = core_db__get_repo_stats(db, r.id);
      auto extra = ben::String("");
      if (st.is_some()) {
        auto s = st.unwrap();
        extra = (ben::String("  [") + ben::to_str(core_util__human_bytes(s.total_size)) + ben::String(" · ") + ben::to_str(s.snapshots_count) + ben::String(" snapshots]"));
      }
      ben::print((ben::String("  ") + ben::to_str(r.id) + ben::String("\t") + ben::to_str(r.kind) + ben::String("\t") + ben::to_str(r.uri) + ben::to_str(extra)));
    } }
  }
  BEN_TRACE_LINE(162);
  ben::print(ben::String(""));
  BEN_TRACE_LINE(163);
  ben::print((ben::String("Backup Plans (") + ben::to_str(__ben_field_or_len(cfg.plans)) + ben::String("):")));
  BEN_TRACE_LINE(164);
  if (cfg.plans.empty()) {
    ben::print(ben::String("  (none configured)"));
  } else {
    { auto __ben_iter = cfg.plans;
    for (const auto& p : __ben_iter) {
      auto last = core_db__last_plan_backup(db, p.id);
      auto last_s = ben::String("never run");
      if (last.is_some()) {
        last_s = (ben::String("last: ") + ben::to_str(ben::RsValue::field_or_status(last.unwrap())));
      }
      ben::print((ben::String("  ") + ben::to_str(p.id) + ben::String("\t-> ") + ben::to_str(p.repo_id) + ben::String("\t") + ben::to_str(core_config__schedule_human_summary(p.schedule)) + ben::String(" (") + ben::to_str(last_s) + ben::String(")")));
    } }
  }
  BEN_TRACE_LINE(173);
  if ((!active.empty())) {
    ben::print(ben::String(""));
    ben::print((ben::String("Active Operations (") + ben::to_str(__ben_field_or_len(active)) + ben::String("):")));
    { auto __ben_iter = active;
    for (const auto& op : __ben_iter) {
      ben::print((ben::String("  #") + ben::to_str(op.op_id) + ben::String(" [") + ben::to_str(op.kind) + ben::String("] ") + ben::to_str(op.repo_id) + ben::String(" ") + ben::to_str(op.percent_done) + ben::String("% ") + ben::to_str(op.phase)));
    } }
  }
  BEN_TRACE_LINE(178);
  sqlite__close(db);
  BEN_TRACE_LINE(179);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_repos() {
  BEN_TRACE_FN("cli___cmd_repos", "src/cli.ben", 181);
  BEN_TRACE_LINE(182);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(183);
  { auto __ben_iter = cfg.repos;
  for (const auto& r : __ben_iter) {
    ben::print((ben::to_str(r.id) + ben::String("\t") + ben::to_str(r.name) + ben::String("\t") + ben::to_str(r.kind) + ben::String("\t") + ben::to_str(r.uri)));
  } }
  BEN_TRACE_LINE(185);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_repo(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_repo", "src/cli.ben", 187);
  BEN_TRACE_LINE(188);
  if (args.empty()) {
    ben::print(ben::String("usage: cairn repo add|test|init|stats|remove ..."));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(191);
  auto sub = ben::get_idx<0>(args);
  BEN_TRACE_LINE(192);
  auto rest = ben::ben_slice(args, static_cast<int64_t>(1LL), static_cast<int64_t>(args.size()));
  BEN_TRACE_LINE(193);
  if ((sub == ben::String("add"))) {
    auto nm = cli___flag_val(rest, ben::String("--name"));
    if (nm.empty()) {
      ben::print(ben::String("cairn: --name is required"));
      return static_cast<int64_t>(1LL);
    }
    auto repo = Repo{{}, ben::move(nm), {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}};
    auto rc = cli___flag_val(rest, ben::String("--rclone"));
    auto uri = cli___flag_val(rest, ben::String("--uri"));
    if ((!rc.empty())) {
      repo.kind = ben::String("rclone");
      auto parts = ben::str_split(rc, ben::String(":"));
      repo.rclone_remote = ben::get_idx<0>(parts);
      if ((__ben_field_or_len(parts) > static_cast<int64_t>(1LL))) {
        repo.rclone_path = ben::get_idx<1>(parts);
      }
    } else {
      if ((!uri.empty())) {
        repo.uri = uri;
        if ((ben::str_starts_with(uri, ben::String("/")) || ben::str_starts_with(uri, ben::String(".")))) {
          repo.kind = ben::String("local");
        } else {
          if (ben::str_starts_with(uri, ben::String("sftp:"))) {
            repo.kind = ben::String("sftp");
          } else {
            if (ben::str_starts_with(uri, ben::String("rest:"))) {
              repo.kind = ben::String("rest");
            } else {
              if (ben::str_starts_with(uri, ben::String("s3:"))) {
                repo.kind = ben::String("s3");
              } else {
                if (ben::str_starts_with(uri, ben::String("b2:"))) {
                  repo.kind = ben::String("b2");
                } else {
                  repo.kind = ben::String("custom");
                }
              }
            }
          }
        }
      } else {
        ben::print(ben::String("cairn: provide --rclone <remote>:<path> or --uri <restic-uri>"));
        return static_cast<int64_t>(1LL);
      }
    }
    auto pf = cli___flag_val(rest, ben::String("--password-file"));
    if ((!pf.empty())) {
      repo.password_source = ben::String("file");
      repo.password_file = ben::move(pf);
    }
    auto cfg = core_config__load_config();
    auto saved = core_config__upsert_repo(cfg, repo);
    auto pw = cli___flag_val(rest, ben::String("--password"));
    if ((!pw.empty())) {
      (void)(core_secrets__save_password(saved.id, saved.name, pw));
    } else {
      if ((saved.password_source == ben::String("keyring"))) {
        auto gpw = core_secrets__generate_password();
        (void)(core_secrets__save_password(saved.id, saved.name, gpw));
        ben::print((ben::String("Generated repository password: ") + ben::to_str(gpw)));
      }
    }
    (void)(core_config__save(cfg));
    if (cli___has_flag(rest, ben::String("--init"))) {
      auto r = core_restic__init_repo(cfg, saved, ben::String(""));
      if ((!static_cast<bool>(r))) {
        ben::print((ben::String("cairn: init failed for '") + ben::to_str(saved.id) + ben::String("'")));
        return static_cast<int64_t>(1LL);
      }
      ben::print((ben::String("Initialized restic repository '") + ben::to_str(saved.id) + ben::String("'.")));
    }
    ben::print((ben::String("Saved repository '") + ben::to_str(saved.id) + ben::String("' (") + ben::to_str(saved.uri) + ben::String(").")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(246);
  if ((sub == ben::String("test"))) {
    auto id = cli___first_pos(rest);
    if (id.empty()) {
      ben::print(ben::String("cairn: specify repository id"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    auto ro = core_config__find_repo(cfg, id);
    if (ro.is_none()) {
      ben::print((ben::String("cairn: repository '") + ben::to_str(id) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    auto tr = core_restic__test_repo(cfg, ro.unwrap(), ben::String(""));
    if ((!tr.remote_info.empty())) {
      ben::print((ben::String("Remote: ") + ben::to_str(tr.remote_info)));
    }
    ben::print(__ben_field_or_msg(tr));
    if ((!tr.ok)) {
      return static_cast<int64_t>(1LL);
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(263);
  if ((sub == ben::String("init"))) {
    auto id = cli___first_pos(rest);
    if (id.empty()) {
      ben::print(ben::String("cairn: specify repository id"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    auto ro = core_config__find_repo(cfg, id);
    if (ro.is_none()) {
      ben::print((ben::String("cairn: repository '") + ben::to_str(id) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    auto r = core_restic__init_repo(cfg, ro.unwrap(), ben::String(""));
    if ((!static_cast<bool>(r))) {
      ben::print(ben::String("cairn: init failed"));
      return static_cast<int64_t>(1LL);
    }
    ben::print((ben::String("Repository '") + ben::to_str(id) + ben::String("' initialized.")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(279);
  if ((sub == ben::String("stats"))) {
    auto id = cli___first_pos(rest);
    if (id.empty()) {
      ben::print(ben::String("cairn: specify repository id"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    auto ro = core_config__find_repo(cfg, id);
    if (ro.is_none()) {
      ben::print((ben::String("cairn: repository '") + ben::to_str(id) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    auto st = core_restic__stats_repo(cfg, ro.unwrap());
    if ((!static_cast<bool>(st))) {
      ben::print(ben::String("cairn: stats failed"));
      return static_cast<int64_t>(1LL);
    }
    auto s = st.unwrap();
    ben::print((ben::String("Repository '") + ben::to_str(id) + ben::String("': ") + ben::to_str(core_util__human_bytes(s.total_size)) + ben::String(" stored (") + ben::to_str(core_util__human_bytes(s.raw_size)) + ben::String(" uncompressed across ") + ben::to_str(s.snapshots_count) + ben::String(" snapshots, ") + ben::to_str(s.total_file_count) + ben::String(" files)")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(296);
  if ((sub == ben::String("remove"))) {
    auto id = cli___first_pos(rest);
    if (id.empty()) {
      ben::print(ben::String("cairn: specify repository id"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    if ((!core_config__remove_repo(cfg, id))) {
      ben::print((ben::String("cairn: repository '") + ben::to_str(id) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    (void)(core_config__save(cfg));
    core_secrets__delete_password(id);
    auto db = core_db__open_db();
    core_db__delete_repo_cache(db, id);
    sqlite__close(db);
    if (cfg.settings.systemd_auto_sync) {
      (void)(core_systemd__sync_timers(cfg));
    }
    ben::print((ben::String("Removed repository '") + ben::to_str(id) + ben::String("' from Cairn (remote data untouched).")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(314);
  ben::print((ben::String("cairn: unknown repo subcommand '") + ben::to_str(sub) + ben::String("'")));
  BEN_TRACE_LINE(315);
  return static_cast<int64_t>(1LL);
}

int64_t cli___cmd_plans() {
  BEN_TRACE_FN("cli___cmd_plans", "src/cli.ben", 317);
  BEN_TRACE_LINE(318);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(319);
  { auto __ben_iter = cfg.plans;
  for (const auto& p : __ben_iter) {
    ben::print((ben::to_str(p.id) + ben::String("\t") + ben::to_str(p.name) + ben::String("\t") + ben::to_str(p.repo_id) + ben::String("\t") + ben::to_str(core_config__schedule_human_summary(p.schedule)) + ben::String("\t") + ben::to_str(string__join(p.paths, ben::String(",")))));
  } }
  BEN_TRACE_LINE(321);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_plan(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_plan", "src/cli.ben", 323);
  BEN_TRACE_LINE(324);
  if (args.empty()) {
    ben::print(ben::String("usage: cairn plan add|remove ..."));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(327);
  auto sub = ben::get_idx<0>(args);
  BEN_TRACE_LINE(328);
  auto rest = ben::ben_slice(args, static_cast<int64_t>(1LL), static_cast<int64_t>(args.size()));
  BEN_TRACE_LINE(329);
  if ((sub == ben::String("add"))) {
    auto nm = cli___flag_val(rest, ben::String("--name"));
    auto rid = cli___flag_val(rest, ben::String("--repo"));
    auto ps = cli___flag_vals(rest, ben::String("--path"));
    if (((nm.empty() || rid.empty()) || ps.empty())) {
      ben::print(ben::String("cairn: --name, --repo, and at least one --path are required"));
      return static_cast<int64_t>(1LL);
    }
    auto preset = cli___flag_val(rest, ben::String("--schedule"));
    if (preset.empty()) {
      preset = ben::String("daily");
    }
    auto tm = cli___flag_val(rest, ben::String("--time"));
    if (tm.empty()) {
      tm = ben::String("02:00");
    }
    auto tags = cli___flag_vals(rest, ben::String("--tag"));
    auto cfg = core_config__load_config();
    auto plan = core_config__upsert_plan(cfg, Plan{{}, ben::move(nm), ben::move(rid), ben::move(ps), {}, {}, {}, ben::move(tags), Schedule{(preset != ben::String("manual")), preset, ben::move(tm), {}, {}, {}, {}, {}, {}}, {}, {}, {}});
    (void)(core_config__save(cfg));
    if (cfg.settings.systemd_auto_sync) {
      (void)(core_systemd__sync_timers(cfg));
    }
    ben::print((ben::String("Saved backup plan '") + ben::to_str(plan.id) + ben::String("' (") + ben::to_str(core_config__schedule_human_summary(plan.schedule)) + ben::String(").")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(356);
  if ((sub == ben::String("remove"))) {
    auto id = cli___first_pos(rest);
    if (id.empty()) {
      ben::print(ben::String("cairn: specify plan id"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    if ((!core_config__remove_plan(cfg, id))) {
      ben::print((ben::String("cairn: plan '") + ben::to_str(id) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    (void)(core_config__save(cfg));
    if (cfg.settings.systemd_auto_sync) {
      (void)(core_systemd__sync_timers(cfg));
    }
    ben::print((ben::String("Removed backup plan '") + ben::to_str(id) + ben::String("'.")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(370);
  ben::print((ben::String("cairn: unknown plan subcommand '") + ben::to_str(sub) + ben::String("'")));
  BEN_TRACE_LINE(371);
  return static_cast<int64_t>(1LL);
}

int64_t cli___cmd_run(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_run", "src/cli.ben", 373);
  BEN_TRACE_LINE(374);
  auto scheduled = cli___has_flag(args, ben::String("--scheduled"));
  BEN_TRACE_LINE(375);
  auto dry_run = cli___has_flag(args, ben::String("--dry-run"));
  BEN_TRACE_LINE(376);
  auto as_json = cli___has_flag(args, ben::String("--json"));
  BEN_TRACE_LINE(377);
  auto pid = cli___first_pos(args);
  BEN_TRACE_LINE(378);
  if (pid.empty()) {
    ben::print(ben::String("usage: cairn run <plan-id> [--scheduled] [--dry-run] [--json]"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(381);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(382);
  auto po = core_config__find_plan(cfg, pid);
  BEN_TRACE_LINE(383);
  if (po.is_none()) {
    ben::print((ben::String("cairn: backup plan '") + ben::to_str(pid) + ben::String("' not found")));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(386);
  auto trig = ben::String("cli");
  BEN_TRACE_LINE(387);
  if (scheduled) {
    trig = ben::String("scheduled");
  }
  BEN_TRACE_LINE(389);
  auto res = core_restic__run_plan(cfg, po.unwrap(), trig, dry_run);
  BEN_TRACE_LINE(390);
  if ((!static_cast<bool>(res))) {
    ben::print(ben::String("cairn: run failed"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(393);
  auto out = res.unwrap();
  BEN_TRACE_LINE(394);
  if (as_json) {
    ben::print(json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("op_id"), out.op_id), json__kv(ben::String("status"), ben::RsValue::field_or_status(out)), json__kv(ben::String("snapshot_id"), out.snapshot_id), json__kv_int(ben::String("files_new"), out.files_new), json__kv_int(ben::String("files_changed"), out.files_changed), json__kv_int(ben::String("bytes_added"), out.bytes_added))));
  } else {
    if (dry_run) {
      ben::print((ben::String("Dry run of plan '") + ben::to_str(pid) + ben::String("' finished [") + ben::to_str(ben::RsValue::field_or_status(out)) + ben::String("]: ") + ben::to_str(out.files_new) + ben::String(" new, ") + ben::to_str(out.files_changed) + ben::String(" changed, ") + ben::to_str(core_util__human_bytes(out.bytes_added))));
    } else {
      ben::print((ben::String("Plan '") + ben::to_str(pid) + ben::String("' finished [") + ben::to_str(ben::RsValue::field_or_status(out)) + ben::String("]: snapshot ") + ben::to_str(out.snapshot_id) + ben::String(" (") + ben::to_str(out.files_new) + ben::String(" new, ") + ben::to_str(out.files_changed) + ben::String(" changed, ") + ben::to_str(core_util__human_bytes(out.bytes_added)) + ben::String(" added)")));
    }
  }
  BEN_TRACE_LINE(407);
  if ((ben::RsValue::field_or_status(out) == ben::String("error"))) {
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(409);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_snapshots(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_snapshots", "src/cli.ben", 411);
  BEN_TRACE_LINE(412);
  auto rid = cli___first_pos(args);
  BEN_TRACE_LINE(413);
  if (rid.empty()) {
    ben::print(ben::String("usage: cairn snapshots <repo-id> [--plan ID] [--json]"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(416);
  auto pfilt = cli___flag_val(args, ben::String("--plan"));
  BEN_TRACE_LINE(417);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(418);
  auto ro = core_config__find_repo(cfg, rid);
  BEN_TRACE_LINE(419);
  if (ro.is_none()) {
    ben::print((ben::String("cairn: repository '") + ben::to_str(rid) + ben::String("' not found")));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(422);
  auto sr = core_restic__refresh_snapshots(cfg, ro.unwrap());
  BEN_TRACE_LINE(423);
  if ((!static_cast<bool>(sr))) {
    ben::print(ben::String("cairn: snapshots failed"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(426);
  auto snaps = sr.unwrap();
  BEN_TRACE_LINE(427);
  if (cli___has_flag(args, ben::String("--json"))) {
    ben::Array<ben::String> arr;
    { auto __ben_iter = snaps;
    for (const auto& s : __ben_iter) {
      if ((pfilt.empty() || (s.plan_id == pfilt))) {
        arr.push_back(json__obj(ben::make_arr_or_tup(json__kv(ben::String("snapshot_id"), s.snapshot_id), json__kv(ben::String("short_id"), s.short_id), json__kv(ben::String("time"), s.time), json__kv(ben::String("plan_id"), s.plan_id))));
      }
    } }
    ben::print(json__arr(arr));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(439);
  { auto __ben_iter = snaps;
  for (const auto& s : __ben_iter) {
    if ((pfilt.empty() || (s.plan_id == pfilt))) {
      auto pid_s = s.plan_id;
      if (pid_s.empty()) {
        pid_s = ben::String("-");
      }
      ben::print((ben::to_str(s.short_id) + ben::String("\t") + ben::to_str(s.time) + ben::String("\t") + ben::to_str(pid_s) + ben::String("\t") + ben::to_str(string__join(s.paths, ben::String(", ")))));
    }
  } }
  BEN_TRACE_LINE(445);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_ls(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_ls", "src/cli.ben", 447);
  BEN_TRACE_LINE(448);
  auto pos = cli___pos_args(args);
  BEN_TRACE_LINE(449);
  if ((__ben_field_or_len(pos) < static_cast<int64_t>(2LL))) {
    ben::print(ben::String("usage: cairn ls <repo-id> <snapshot-id> [path]"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(452);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(453);
  auto ro = core_config__find_repo(cfg, ben::get_idx<0>(pos));
  BEN_TRACE_LINE(454);
  if (ro.is_none()) {
    ben::print((ben::String("cairn: repository '") + ben::to_str(ben::get_idx<0>(pos)) + ben::String("' not found")));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(457);
  auto dir = ben::String("/");
  BEN_TRACE_LINE(458);
  if ((__ben_field_or_len(pos) >= static_cast<int64_t>(3LL))) {
    dir = ben::get_idx<2>(pos);
  }
  BEN_TRACE_LINE(460);
  auto nr = core_restic__ls_snapshot(cfg, ro.unwrap(), ben::get_idx<1>(pos), dir);
  BEN_TRACE_LINE(461);
  if ((!static_cast<bool>(nr))) {
    ben::print(ben::String("cairn: ls failed"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(464);
  { auto __ben_iter = nr.unwrap();
  for (const auto& n : __ben_iter) {
    auto k = ben::String("FILE");
    if ((n.kind == ben::String("dir"))) {
      k = ben::String("DIR ");
    }
    ben::print((ben::to_str(k) + ben::String("\t") + ben::to_str(core_util__human_bytes(n.size)) + ben::String("\t") + ben::to_str(n.path)));
  } }
  BEN_TRACE_LINE(469);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_restore(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_restore", "src/cli.ben", 471);
  BEN_TRACE_LINE(472);
  auto pos = cli___pos_args(args);
  BEN_TRACE_LINE(473);
  auto target = cli___flag_val(args, ben::String("--target"));
  BEN_TRACE_LINE(474);
  if (((__ben_field_or_len(pos) < static_cast<int64_t>(2LL)) || target.empty())) {
    ben::print(ben::String("usage: cairn restore <repo-id> <snapshot-id> --target <dir> [--include <path>...]"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(477);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(478);
  auto ro = core_config__find_repo(cfg, ben::get_idx<0>(pos));
  BEN_TRACE_LINE(479);
  if (ro.is_none()) {
    ben::print((ben::String("cairn: repository '") + ben::to_str(ben::get_idx<0>(pos)) + ben::String("' not found")));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(482);
  auto incs = cli___flag_vals(args, ben::String("--include"));
  BEN_TRACE_LINE(483);
  auto r = core_restic__restore_snapshot(cfg, ro.unwrap(), ben::get_idx<1>(pos), target, incs, ben::String("cli"));
  BEN_TRACE_LINE(484);
  if ((!static_cast<bool>(r))) {
    ben::print(ben::String("cairn: restore failed"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(487);
  ben::print((ben::String("Restored snapshot ") + ben::to_str(ben::get_idx<1>(pos)) + ben::String(" to ") + ben::to_str(target) + ben::String(".")));
  BEN_TRACE_LINE(488);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_forget(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_forget", "src/cli.ben", 490);
  BEN_TRACE_LINE(491);
  auto rid = cli___first_pos(args);
  BEN_TRACE_LINE(492);
  if (rid.empty()) {
    ben::print(ben::String("usage: cairn forget <repo-id> [--plan ID | --snapshot ID] [--prune]"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(495);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(496);
  auto ro = core_config__find_repo(cfg, rid);
  BEN_TRACE_LINE(497);
  if (ro.is_none()) {
    ben::print((ben::String("cairn: repository '") + ben::to_str(rid) + ben::String("' not found")));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(500);
  auto prune = cli___has_flag(args, ben::String("--prune"));
  BEN_TRACE_LINE(501);
  auto sid = cli___flag_val(args, ben::String("--snapshot"));
  BEN_TRACE_LINE(502);
  auto pid = cli___flag_val(args, ben::String("--plan"));
  BEN_TRACE_LINE(503);
  if ((!sid.empty())) {
    auto r = core_restic__forget_snapshot(cfg, ro.unwrap(), sid, prune);
    if ((!static_cast<bool>(r))) {
      ben::print(ben::String("cairn: forget failed"));
      return static_cast<int64_t>(1LL);
    }
    ben::print((ben::String("Forgot snapshot ") + ben::to_str(sid) + ben::String(".")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(510);
  if ((!pid.empty())) {
    auto po = core_config__find_plan(cfg, pid);
    if (po.is_none()) {
      ben::print((ben::String("cairn: plan '") + ben::to_str(pid) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    auto pl = po.unwrap();
    if (prune) {
      pl.retention.prune_after_forget = true;
    }
    auto r = core_restic__forget_plan(cfg, ro.unwrap(), pl, ben::String("cli"));
    if ((!static_cast<bool>(r))) {
      ben::print(ben::String("cairn: forget failed"));
      return static_cast<int64_t>(1LL);
    }
    ben::print((ben::String("Applied retention policy for plan '") + ben::to_str(pid) + ben::String("'.")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(524);
  ben::print(ben::String("cairn: specify --plan <id> or --snapshot <id>"));
  BEN_TRACE_LINE(525);
  return static_cast<int64_t>(1LL);
}

int64_t cli___cmd_prune(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_prune", "src/cli.ben", 527);
  BEN_TRACE_LINE(528);
  auto rid = cli___first_pos(args);
  BEN_TRACE_LINE(529);
  if (rid.empty()) {
    ben::print(ben::String("usage: cairn prune <repo-id> [--scheduled]"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(532);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(533);
  auto ro = core_config__find_repo(cfg, rid);
  BEN_TRACE_LINE(534);
  if (ro.is_none()) {
    ben::print((ben::String("cairn: repository '") + ben::to_str(rid) + ben::String("' not found")));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(537);
  auto trig = ben::String("cli");
  BEN_TRACE_LINE(538);
  if (cli___has_flag(args, ben::String("--scheduled"))) {
    trig = ben::String("scheduled");
  }
  BEN_TRACE_LINE(540);
  auto r = core_restic__prune_repo(cfg, ro.unwrap(), trig);
  BEN_TRACE_LINE(541);
  if ((!static_cast<bool>(r))) {
    ben::print(ben::String("cairn: prune failed"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(544);
  ben::print((ben::String("Pruned repository '") + ben::to_str(rid) + ben::String("'.")));
  BEN_TRACE_LINE(545);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_check(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_check", "src/cli.ben", 547);
  BEN_TRACE_LINE(548);
  auto rid = cli___first_pos(args);
  BEN_TRACE_LINE(549);
  if (rid.empty()) {
    ben::print(ben::String("usage: cairn check <repo-id> [--scheduled] [--read-data-subset 5%]"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(552);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(553);
  auto ro = core_config__find_repo(cfg, rid);
  BEN_TRACE_LINE(554);
  if (ro.is_none()) {
    ben::print((ben::String("cairn: repository '") + ben::to_str(rid) + ben::String("' not found")));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(557);
  auto trig = ben::String("cli");
  BEN_TRACE_LINE(558);
  if (cli___has_flag(args, ben::String("--scheduled"))) {
    trig = ben::String("scheduled");
  }
  BEN_TRACE_LINE(560);
  auto sub = cli___flag_val(args, ben::String("--read-data-subset"));
  BEN_TRACE_LINE(561);
  auto r = core_restic__check_repo(cfg, ro.unwrap(), sub, trig);
  BEN_TRACE_LINE(562);
  if ((!static_cast<bool>(r))) {
    ben::print(ben::String("cairn: check failed"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(565);
  ben::print((ben::String("Repository '") + ben::to_str(rid) + ben::String("' passed integrity check.")));
  BEN_TRACE_LINE(566);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_unlock(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_unlock", "src/cli.ben", 568);
  BEN_TRACE_LINE(569);
  auto rid = cli___first_pos(args);
  BEN_TRACE_LINE(570);
  if (rid.empty()) {
    ben::print(ben::String("usage: cairn unlock <repo-id>"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(573);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(574);
  auto ro = core_config__find_repo(cfg, rid);
  BEN_TRACE_LINE(575);
  if (ro.is_none()) {
    ben::print((ben::String("cairn: repository '") + ben::to_str(rid) + ben::String("' not found")));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(578);
  auto r = core_restic__unlock_repo(cfg, ro.unwrap(), ben::String("cli"));
  BEN_TRACE_LINE(579);
  if ((!static_cast<bool>(r))) {
    ben::print(ben::String("cairn: unlock failed"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(582);
  ben::print((ben::String("Unlocked repository '") + ben::to_str(rid) + ben::String("'.")));
  BEN_TRACE_LINE(583);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_timers(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_timers", "src/cli.ben", 585);
  BEN_TRACE_LINE(586);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(587);
  if (((!args.empty()) && (ben::get_idx<0>(args) == ben::String("sync")))) {
    auto rep = core_systemd__sync_timers(cfg);
    ben::print((ben::String("Synced ") + ben::to_str(core_systemd__scheduler_backend_name()) + ben::String(": ") + ben::to_str(__ben_field_or_len(rep.enabled)) + ben::String(" enabled, ") + ben::to_str(__ben_field_or_len(rep.removed)) + ben::String(" removed.")));
    { auto __ben_iter = rep.warnings;
    for (const auto& w : __ben_iter) {
      ben::print((ben::String("warning: ") + ben::to_str(w)));
    } }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(593);
  auto timers = core_systemd__list_timer_statuses(cfg);
  BEN_TRACE_LINE(594);
  if (timers.empty()) {
    ben::print(ben::String("No scheduled timers."));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(597);
  { auto __ben_iter = timers;
  for (const auto& t : __ben_iter) {
    auto st = ben::String("off");
    if (t.active) {
      st = ben::String("active");
    } else {
      if (t.enabled) {
        st = ben::String("enabled");
      }
    }
    ben::print((ben::to_str(t.unit) + ben::String("\t") + ben::to_str(st) + ben::String("\t") + ben::to_str(t.summary) + ben::String("\t") + ben::to_str(t.calendar)));
  } }
  BEN_TRACE_LINE(604);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_rclone(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_rclone", "src/cli.ben", 606);
  BEN_TRACE_LINE(607);
  if (((!args.empty()) && (ben::get_idx<0>(args) != ben::String("remotes")))) {
    ben::print(ben::String("usage: cairn rclone remotes"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(610);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(611);
  auto ov = core_rclone__list_remotes(cfg.settings.rclone_binary);
  BEN_TRACE_LINE(612);
  if ((!ov.available)) {
    ben::print(ben::String("rclone is not installed or not on PATH."));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(615);
  { auto __ben_iter = ov.remotes;
  for (const auto& r : __ben_iter) {
    ben::print((ben::to_str(r.name) + ben::String("\t") + ben::to_str(r.title) + ben::String("\t") + ben::to_str(r.summary)));
  } }
  BEN_TRACE_LINE(617);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_history(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_history", "src/cli.ben", 619);
  BEN_TRACE_LINE(620);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(621);
  if (((!args.empty()) && (ben::get_idx<0>(args) == ben::String("clear")))) {
    if (cli___has_flag(args, ben::String("--errors"))) {
      auto n = core_db__clear_errors(db);
      sqlite__close(db);
      ben::print((ben::String("Cleared ") + ben::to_str(n) + ben::String(" error/warning entries.")));
      return static_cast<int64_t>(0LL);
    }
    auto n = core_db__clear_operations(db);
    sqlite__close(db);
    ben::print((ben::String("Cleared ") + ben::to_str(n) + ben::String(" history entries.")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(631);
  auto repo = cli___flag_val(args, ben::String("--repo"));
  BEN_TRACE_LINE(632);
  auto plan = cli___flag_val(args, ben::String("--plan"));
  BEN_TRACE_LINE(633);
  auto lim_s = cli___flag_val(args, ben::String("--limit"));
  BEN_TRACE_LINE(634);
  int64_t lim = static_cast<int64_t>(25LL);
  BEN_TRACE_LINE(635);
  if ((!lim_s.empty())) {
    lim = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(lim_s)), static_cast<int64_t>(25LL));
  }
  BEN_TRACE_LINE(637);
  auto ops = core_db__list_operations(db, repo, plan, lim);
  BEN_TRACE_LINE(638);
  sqlite__close(db);
  BEN_TRACE_LINE(639);
  if (ops.empty()) {
    ben::print(ben::String("No operation history."));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(642);
  { auto __ben_iter = ops;
  for (const auto& op : __ben_iter) {
    auto dt = core_util__fmt_date_ms(op.started_at);
    auto tgt = op.repo_id;
    if ((!op.plan_id.empty())) {
      tgt = op.plan_id;
    }
    auto info = op.snapshot_id;
    if ((!op.error_message.empty())) {
      info = op.error_message;
    } else {
      if ((op.bytes_added > static_cast<int64_t>(0LL))) {
        info = (ben::String("+") + ben::to_str(core_util__human_bytes(op.bytes_added)));
      }
    }
    ben::print((ben::String("#") + ben::to_str(op.id) + ben::String("\t") + ben::to_str(dt) + ben::String("\t") + ben::to_str(op.kind) + ben::String("\t") + ben::to_str(ben::RsValue::field_or_status(op)) + ben::String("\t") + ben::to_str(tgt) + ben::String("\t") + ben::to_str(info)));
  } }
  BEN_TRACE_LINE(653);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_restic(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_restic", "src/cli.ben", 655);
  BEN_TRACE_LINE(656);
  if (args.empty()) {
    ben::print(ben::String("usage: cairn restic <repo-id> -- <restic-args...>"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(659);
  auto rid = ben::get_idx<0>(args);
  BEN_TRACE_LINE(660);
  auto cfg = core_config__load_config();
  BEN_TRACE_LINE(661);
  auto ro = core_config__find_repo(cfg, rid);
  BEN_TRACE_LINE(662);
  if (ro.is_none()) {
    ben::print((ben::String("cairn: repository '") + ben::to_str(rid) + ben::String("' not found")));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(665);
  auto rest = ben::ben_slice(args, static_cast<int64_t>(1LL), static_cast<int64_t>(args.size()));
  BEN_TRACE_LINE(666);
  if (((!rest.empty()) && (ben::get_idx<0>(rest) == ben::String("--")))) {
    rest = ben::ben_slice(rest, static_cast<int64_t>(1LL), static_cast<int64_t>(rest.size()));
  }
  BEN_TRACE_LINE(668);
  auto res = core_restic__raw_command(cfg, ro.unwrap(), rest);
  BEN_TRACE_LINE(669);
  if ((!static_cast<bool>(res))) {
    ben::print(ben::String("cairn: restic command failed"));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(672);
  auto pair = res.unwrap();
  BEN_TRACE_LINE(673);
  if ((!ben::get_idx<1>(pair).empty())) {
    ben::print(ben::get_idx<1>(pair));
  }
  BEN_TRACE_LINE(675);
  if ((ben::get_idx<0>(pair) != ben::String("0"))) {
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(677);
  return static_cast<int64_t>(0LL);
}

int64_t cli___cmd_btrfs(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___cmd_btrfs", "src/cli.ben", 679);
  BEN_TRACE_LINE(680);
  if (args.empty()) {
    ben::print(ben::String("usage: cairn btrfs mounts|plans|add|snap|list|restore|delete|remove ..."));
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(683);
  auto sub = ben::get_idx<0>(args);
  BEN_TRACE_LINE(684);
  auto rest = ben::ben_slice(args, static_cast<int64_t>(1LL), static_cast<int64_t>(args.size()));
  BEN_TRACE_LINE(685);
  if ((sub == ben::String("mounts"))) {
    auto ov = core_btrfs__overview();
    if ((!ov.available)) {
      ben::print(ben::String("No mounted Btrfs filesystems detected (or btrfs-progs not installed)."));
      return static_cast<int64_t>(0LL);
    }
    { auto __ben_iter = ov.mounts;
    for (const auto& m : __ben_iter) {
      ben::print((ben::to_str(m.mount_point) + ben::String("\t") + ben::to_str(m.subvol) + ben::String("\t") + ben::to_str(m.device)));
    } }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(693);
  if ((sub == ben::String("plans"))) {
    auto cfg = core_config__load_config();
    { auto __ben_iter = cfg.btrfs_plans;
    for (const auto& p : __ben_iter) {
      ben::print((ben::to_str(p.id) + ben::String("\t") + ben::to_str(p.name) + ben::String("\t") + ben::to_str(p.source_subvolume) + ben::String("\t") + ben::to_str(p.snapshot_dir) + ben::String("\t") + ben::to_str(core_config__schedule_human_summary(p.schedule))));
    } }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(698);
  if ((sub == ben::String("add"))) {
    auto nm = cli___flag_val(rest, ben::String("--name"));
    auto src = cli___flag_val(rest, ben::String("--source"));
    auto dst = cli___flag_val(rest, ben::String("--dest"));
    if (((nm.empty() || src.empty()) || dst.empty())) {
      ben::print(ben::String("cairn: --name, --source, and --dest are required"));
      return static_cast<int64_t>(1LL);
    }
    auto preset = cli___flag_val(rest, ben::String("--schedule"));
    if (preset.empty()) {
      preset = ben::String("hourly");
    }
    auto tm = cli___flag_val(rest, ben::String("--time"));
    if (tm.empty()) {
      tm = ben::String("00:00");
    }
    auto cfg = core_config__load_config();
    auto saved = core_config__upsert_btrfs_plan(cfg, BtrfsPlan{{}, ben::move(nm), ben::move(src), ben::move(dst), (!cli___has_flag(rest, ben::String("--writable"))), cli___has_flag(rest, ben::String("--pkexec")), Schedule{(preset != ben::String("manual")), preset, ben::move(tm), {}, {}, {}, {}, {}, {}}, {}, {}, {}, {}, {}, {}});
    (void)(core_config__save(cfg));
    if (cfg.settings.systemd_auto_sync) {
      (void)(core_systemd__sync_timers(cfg));
    }
    ben::print((ben::String("Saved Btrfs snapshot plan '") + ben::to_str(saved.id) + ben::String("' (") + ben::to_str(core_config__schedule_human_summary(saved.schedule)) + ben::String(").")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(725);
  if ((sub == ben::String("snap"))) {
    auto id = cli___first_pos(rest);
    if (id.empty()) {
      ben::print(ben::String("usage: cairn btrfs snap <plan-id> [--scheduled]"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    auto po = core_config__find_btrfs_plan(cfg, id);
    if (po.is_none()) {
      ben::print((ben::String("cairn: btrfs plan '") + ben::to_str(id) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    auto trig = ben::String("cli");
    if (cli___has_flag(rest, ben::String("--scheduled"))) {
      trig = ben::String("scheduled");
    }
    auto sr = core_btrfs__take_snapshot(cfg, po.unwrap(), trig);
    if ((!static_cast<bool>(sr))) {
      ben::print(ben::String("cairn: btrfs snapshot failed"));
      return static_cast<int64_t>(1LL);
    }
    auto s = sr.unwrap();
    ben::print((ben::String("Created Btrfs snapshot '") + ben::to_str(s.name) + ben::String("' at ") + ben::to_str(s.path) + ben::String(".")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(745);
  if ((sub == ben::String("list"))) {
    auto id = cli___first_pos(rest);
    if (id.empty()) {
      ben::print(ben::String("usage: cairn btrfs list <plan-id>"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    auto po = core_config__find_btrfs_plan(cfg, id);
    if (po.is_none()) {
      ben::print((ben::String("cairn: btrfs plan '") + ben::to_str(id) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    { auto __ben_iter = core_btrfs__list_snapshots(po.unwrap());
    for (const auto& s : __ben_iter) {
      ben::print((ben::to_str(s.name) + ben::String("\t") + ben::to_str(s.created_at) + ben::String("\t") + ben::to_str(s.path)));
    } }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(758);
  if ((sub == ben::String("restore"))) {
    auto pos = cli___pos_args(rest);
    auto target = cli___flag_val(rest, ben::String("--target"));
    if (((__ben_field_or_len(pos) < static_cast<int64_t>(2LL)) || target.empty())) {
      ben::print(ben::String("usage: cairn btrfs restore <plan-id> <snapshot-name> --target <dir> [--path <rel>...]"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    auto po = core_config__find_btrfs_plan(cfg, ben::get_idx<0>(pos));
    if (po.is_none()) {
      ben::print((ben::String("cairn: btrfs plan '") + ben::to_str(ben::get_idx<0>(pos)) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    auto ps = cli___flag_vals(rest, ben::String("--path"));
    auto r = core_btrfs__restore_files(po.unwrap(), ben::get_idx<1>(pos), target, ps);
    if ((!static_cast<bool>(r))) {
      ben::print(ben::String("cairn: btrfs restore failed"));
      return static_cast<int64_t>(1LL);
    }
    ben::print((ben::String("Restored Btrfs snapshot '") + ben::to_str(ben::get_idx<1>(pos)) + ben::String("' into ") + ben::to_str(target) + ben::String(".")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(776);
  if ((sub == ben::String("delete"))) {
    auto pos = cli___pos_args(rest);
    if ((__ben_field_or_len(pos) < static_cast<int64_t>(2LL))) {
      ben::print(ben::String("usage: cairn btrfs delete <plan-id> <snapshot-name>"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    auto po = core_config__find_btrfs_plan(cfg, ben::get_idx<0>(pos));
    if (po.is_none()) {
      ben::print((ben::String("cairn: btrfs plan '") + ben::to_str(ben::get_idx<0>(pos)) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    auto r = core_btrfs__delete_snapshot(po.unwrap(), ben::get_idx<1>(pos));
    if ((!static_cast<bool>(r))) {
      ben::print(ben::String("cairn: btrfs delete failed"));
      return static_cast<int64_t>(1LL);
    }
    ben::print((ben::String("Deleted Btrfs snapshot '") + ben::to_str(ben::get_idx<1>(pos)) + ben::String("'.")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(792);
  if ((sub == ben::String("remove"))) {
    auto id = cli___first_pos(rest);
    if (id.empty()) {
      ben::print(ben::String("usage: cairn btrfs remove <plan-id>"));
      return static_cast<int64_t>(1LL);
    }
    auto cfg = core_config__load_config();
    if ((!core_config__remove_btrfs_plan(cfg, id))) {
      ben::print((ben::String("cairn: btrfs plan '") + ben::to_str(id) + ben::String("' not found")));
      return static_cast<int64_t>(1LL);
    }
    (void)(core_config__save(cfg));
    if (cfg.settings.systemd_auto_sync) {
      (void)(core_systemd__sync_timers(cfg));
    }
    ben::print((ben::String("Removed Btrfs snapshot plan '") + ben::to_str(id) + ben::String("'.")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(806);
  ben::print((ben::String("cairn: unknown btrfs subcommand '") + ben::to_str(sub) + ben::String("'")));
  BEN_TRACE_LINE(807);
  return static_cast<int64_t>(1LL);
}

int64_t cli__run_cli(const ben::String& cmd, const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli__run_cli", "src/cli.ben", 809);
  BEN_TRACE_LINE(810);
  return [&]() -> int64_t { auto __m = (cmd); if (__m == ben::String("status")) { return cli___cmd_status(args);
} else if (__m == ben::String("repos")) { return cli___cmd_repos();
} else if (__m == ben::String("repo")) { return cli___cmd_repo(args);
} else if (__m == ben::String("plans")) { return cli___cmd_plans();
} else if (__m == ben::String("plan")) { return cli___cmd_plan(args);
} else if (__m == ben::String("btrfs")) { return cli___cmd_btrfs(args);
} else if (__m == ben::String("run")) { return cli___cmd_run(args);
} else if (__m == ben::String("snapshots")) { return cli___cmd_snapshots(args);
} else if (__m == ben::String("ls")) { return cli___cmd_ls(args);
} else if (__m == ben::String("restore")) { return cli___cmd_restore(args);
} else if (__m == ben::String("forget")) { return cli___cmd_forget(args);
} else if (__m == ben::String("prune")) { return cli___cmd_prune(args);
} else if (__m == ben::String("check")) { return cli___cmd_check(args);
} else if (__m == ben::String("unlock")) { return cli___cmd_unlock(args);
} else if (__m == ben::String("timers")) { return cli___cmd_timers(args);
} else if (__m == ben::String("rclone")) { return cli___cmd_rclone(args);
} else if (__m == ben::String("history")) { return cli___cmd_history(args);
} else if (__m == ben::String("restic")) { return cli___cmd_restic(args);
} else { ben::print((ben::String("cairn: unknown command '") + ben::to_str(cmd) + ben::String("'")));
return static_cast<int64_t>(1LL);
} }();
}

