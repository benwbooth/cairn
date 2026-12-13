#include "ben_common.hpp"

ben::String core_restic__restic_binary(const CairnConfig& cfg) {
  BEN_TRACE_FN("core_restic__restic_binary", "src/core_restic.ben", 42);
  BEN_TRACE_LINE(43);
  if ((!cfg.settings.restic_binary.trim().empty())) {
    return cfg.settings.restic_binary.trim();
  }
  BEN_TRACE_LINE(45);
  auto ev = ben::or_else(ben::env_get(ben::String("CAIRN_RESTIC")), ben::String(""));
  BEN_TRACE_LINE(46);
  if ((!ev.trim().empty())) {
    return ev.trim();
  }
  BEN_TRACE_LINE(48);
  auto w = process__which(ben::String("restic"));
  BEN_TRACE_LINE(49);
  if ((!w.empty())) {
    return w;
  }
  BEN_TRACE_LINE(51);
  if (fs__path_exists(ben::String("/run/current-system/sw/bin/restic"))) {
    return ben::String("/run/current-system/sw/bin/restic");
  }
  BEN_TRACE_LINE(53);
  return ben::String("restic");
}

ben::String core_restic__restic_version(const CairnConfig& cfg) {
  BEN_TRACE_FN("core_restic__restic_version", "src/core_restic.ben", 55);
  BEN_TRACE_LINE(56);
  auto r = process__run_cmd(core_restic__restic_binary(cfg), [&]() { auto _v0 = ben::String("version"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(57);
  if ((!static_cast<bool>(r))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(59);
  auto lines = ben::str_split(ben::or_else(r, ben::String("")), ben::String("\n"));
  BEN_TRACE_LINE(60);
  if (lines.empty()) {
    return ben::String("");
  }
  BEN_TRACE_LINE(62);
  return ben::get_idx<0>(lines).trim();
}

bool core_restic__cairn_restic_available() {
  BEN_TRACE_FN("core_restic__cairn_restic_available", "src/core_restic.ben", 64);
  BEN_TRACE_LINE(65);
  return (!core_restic__restic_version(CairnConfig{{}, {}, {}, {}, {}}).empty());
}

bool core_restic__cairn_rclone_available() {
  BEN_TRACE_FN("core_restic__cairn_rclone_available", "src/core_restic.ben", 67);
  BEN_TRACE_LINE(68);
  return (!core_rclone__rclone_version(ben::String("")).empty());
}

ben::Result<ben::String, ProcessError> core_restic___run_restic_with_env(const CairnConfig& cfg, const Repo& repo, const ben::String& pw, const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("core_restic___run_restic_with_env", "src/core_restic.ben", 70);
  BEN_TRACE_LINE(71);
  ben::Array<ben::String> full;
  BEN_TRACE_LINE(72);
  auto rc = core_rclone__rclone_binary(cfg.settings.rclone_binary);
  BEN_TRACE_LINE(73);
  auto rc_dir = fs__parent_dir(rc);
  BEN_TRACE_LINE(74);
  auto old_path = ben::or_else(ben::env_get(ben::String("PATH")), ben::String("/usr/bin:/bin"));
  BEN_TRACE_LINE(75);
  auto path_val = old_path;
  BEN_TRACE_LINE(76);
  if (((!rc_dir.empty()) && (!ben::contains_any(old_path, rc_dir)))) {
    path_val = (ben::to_str(rc_dir) + ben::String(":") + ben::to_str(old_path));
  }
  BEN_TRACE_LINE(78);
  full.push_back((ben::String("RESTIC_REPOSITORY=") + ben::to_str(repo.uri)));
  BEN_TRACE_LINE(79);
  full.push_back((ben::String("RESTIC_PASSWORD=") + ben::to_str(pw)));
  BEN_TRACE_LINE(80);
  full.push_back((ben::String("RESTIC_CACHE_DIR=") + ben::to_str(core_paths__restic_cache_dir())));
  BEN_TRACE_LINE(81);
  full.push_back((ben::String("PATH=") + ben::to_str(path_val)));
  BEN_TRACE_LINE(82);
  full.push_back(core_restic__restic_binary(cfg));
  BEN_TRACE_LINE(83);
  { auto __ben_iter = repo.flags;
  for (const auto& f : __ben_iter) {
    if ((!f.trim().empty())) {
      full.push_back(f.trim());
    }
  } }
  BEN_TRACE_LINE(86);
  { auto __ben_iter = args;
  for (const auto& a : __ben_iter) {
    full.push_back(a);
  } }
  BEN_TRACE_LINE(88);
  auto r = ben::proc_exec(ben::String("env"), full);
  BEN_TRACE_LINE(89);
  if ((!static_cast<bool>(r))) {
    return __ben_try_err(ben::String("restic command failed"));
  }
  BEN_TRACE_LINE(91);
  return ben::or_else(r, ben::String(""));
}

ben::Result<ben::String, ProcessError> core_restic___require_pw(const Repo& repo, const ben::String& pw_override) {
  BEN_TRACE_FN("core_restic___require_pw", "src/core_restic.ben", 93);
  BEN_TRACE_LINE(94);
  if ((!pw_override.trim().empty())) {
    return pw_override.trim();
  }
  BEN_TRACE_LINE(96);
  auto pw = core_secrets__get_password(repo);
  BEN_TRACE_LINE(97);
  if (pw.empty()) {
    return __ben_try_err((ben::String("Missing password for repository '") + ben::to_str(repo.name) + ben::String("'")));
  }
  BEN_TRACE_LINE(99);
  return pw;
}

RepoTestResult core_restic__test_repo(const CairnConfig& cfg, const Repo& repo, const ben::String& pw_override) {
  BEN_TRACE_FN("core_restic__test_repo", "src/core_restic.ben", 101);
  BEN_TRACE_LINE(102);
  auto remote_info = ben::String("");
  BEN_TRACE_LINE(103);
  if (((repo.kind == ben::String("rclone")) && (!repo.rclone_remote.empty()))) {
    auto tr = core_rclone__test_remote(cfg.settings.rclone_binary, repo.rclone_remote);
    if ((!static_cast<bool>(tr))) {
      return RepoTestResult{false, false, (ben::String("rclone remote '") + ben::to_str(repo.rclone_remote) + ben::String("' failed")), ben::String("")};
    }
    remote_info = ben::or_else(tr, ben::String(""));
  }
  BEN_TRACE_LINE(113);
  auto pw_res = core_restic___require_pw(repo, pw_override);
  BEN_TRACE_LINE(114);
  if ((!static_cast<bool>(pw_res))) {
    return RepoTestResult{false, false, ben::String("Repository password is missing"), remote_info};
  }
  BEN_TRACE_LINE(121);
  auto pw = ben::or_else(pw_res, ben::String(""));
  BEN_TRACE_LINE(122);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, ben::make_arr_or_tup(ben::String("cat"), ben::String("config")));
  BEN_TRACE_LINE(123);
  if (static_cast<bool>(res)) {
    return RepoTestResult{true, true, ben::String("Connected to initialized restic repository."), remote_info};
  }
  BEN_TRACE_LINE(130);
  return RepoTestResult{false, false, ben::String("Repository not initialized or unreachable."), ben::move(remote_info)};
}

ben::Result<ben::Unit, ProcessError> core_restic__init_repo(const CairnConfig& cfg, const Repo& repo, const ben::String& pw_override) {
  BEN_TRACE_FN("core_restic__init_repo", "src/core_restic.ben", 137);
  BEN_TRACE_LINE(138);
  auto __try_pw = core_restic___require_pw(repo, pw_override);
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(139);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(140);
  auto op_id = core_db__start_operation(db, ben::String("init"), repo.id, ben::String(""), ben::String(""), ben::String("manual"));
  BEN_TRACE_LINE(141);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, [&]() { auto _v0 = ben::String("init"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(142);
  if (static_cast<bool>(res)) {
    core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("success"), {}, {}, {}, {}, {}, {}, {}, {}, {}, (ben::String("Initialized repository ") + ben::to_str(repo.uri)), {}});
    sqlite__close(db);
    return ben::Unit{};
  }
  BEN_TRACE_LINE(146);
  core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("error"), {}, {}, {}, {}, {}, {}, {}, static_cast<int64_t>(0LL), {}, ben::String("restic init failed"), ben::String("restic init failed")});
  BEN_TRACE_LINE(147);
  sqlite__close(db);
  BEN_TRACE_LINE(148);
  BEN_TRACE_LINE(148);
  return __ben_try_err((ben::String("restic init failed for '") + ben::to_str(repo.id) + ben::String("'")));
}

ben::String core_restic___plan_id_from_tags(const ben::Array<ben::String>& tags) {
  BEN_TRACE_FN("core_restic___plan_id_from_tags", "src/core_restic.ben", 150);
  BEN_TRACE_LINE(151);
  { auto __ben_iter = tags;
  for (const auto& tg : __ben_iter) {
    if (ben::str_starts_with(tg, ben::String("cairn:plan:"))) {
      return ben::ben_slice(tg, static_cast<int64_t>(11LL), static_cast<int64_t>(tg.size()));
    }
  } }
  BEN_TRACE_LINE(154);
  return ben::String("");
}

ben::Result<ben::Array<CachedSnapshot>, ProcessError> core_restic__refresh_snapshots(const CairnConfig& cfg, const Repo& repo) {
  BEN_TRACE_FN("core_restic__refresh_snapshots", "src/core_restic.ben", 156);
  BEN_TRACE_LINE(157);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(158);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, ben::make_arr_or_tup(ben::String("snapshots"), ben::String("--json")));
  BEN_TRACE_LINE(159);
  if ((!static_cast<bool>(res))) {
    return __ben_try_err((ben::String("restic snapshots failed for '") + ben::to_str(repo.id) + ben::String("'")));
  }
  BEN_TRACE_LINE(161);
  auto raw = ben::or_else(res, ben::String("[]")).trim();
  BEN_TRACE_LINE(162);
  ben::Array<CachedSnapshot> snaps;
  BEN_TRACE_LINE(163);
  { auto __ben_iter = core_util__json_array_items(raw);
  for (const auto& item : __ben_iter) {
    auto es = core_util__json_object_entries(item);
    auto sid = core_util__val_as_str(core_util__entry_lookup(es, ben::String("id")), ben::String(""));
    auto sh = core_util__val_as_str(core_util__entry_lookup(es, ben::String("short_id")), ben::String(""));
    auto tm = core_util__val_as_str(core_util__entry_lookup(es, ben::String("time")), ben::String(""));
    auto hn = core_util__val_as_str(core_util__entry_lookup(es, ben::String("hostname")), ben::String(""));
    auto un = core_util__val_as_str(core_util__entry_lookup(es, ben::String("username")), ben::String(""));
    auto ps = core_util__json_array_strings(core_util__entry_lookup(es, ben::String("paths")));
    auto tgs = core_util__json_array_strings(core_util__entry_lookup(es, ben::String("tags")));
    auto pid = core_restic___plan_id_from_tags(tgs);
    auto short_id_v = sh;
    if ((short_id_v.empty() && (__ben_field_or_len(sid) >= static_cast<int64_t>(8LL)))) {
      short_id_v = ben::ben_slice(sid, static_cast<int64_t>(0LL), static_cast<int64_t>(8LL));
    }
    if ((!sid.empty())) {
      snaps.push_back(CachedSnapshot{repo.id, sid, short_id_v, tm, hn, un, ps, tgs, pid, {}, {}, {}});
    }
  } }
  BEN_TRACE_LINE(188);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(189);
  core_db__replace_snapshots(db, repo.id, snaps);
  BEN_TRACE_LINE(190);
  sqlite__close(db);
  BEN_TRACE_LINE(191);
  return snaps;
}

ben::Result<CachedRepoStats, ProcessError> core_restic__stats_repo(const CairnConfig& cfg, const Repo& repo) {
  BEN_TRACE_FN("core_restic__stats_repo", "src/core_restic.ben", 193);
  BEN_TRACE_LINE(194);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(195);
  auto r1 = core_restic___run_restic_with_env(cfg, repo, pw, ben::make_arr_or_tup(ben::String("stats"), ben::String("--mode"), ben::String("raw-data"), ben::String("--json")));
  BEN_TRACE_LINE(196);
  if ((!static_cast<bool>(r1))) {
    return __ben_try_err((ben::String("restic stats failed for '") + ben::to_str(repo.id) + ben::String("'")));
  }
  BEN_TRACE_LINE(198);
  auto e1 = core_util__json_object_entries(ben::or_else(r1, ben::String("{}")));
  BEN_TRACE_LINE(199);
  auto total_size = core_util__val_as_i64(core_util__entry_lookup(e1, ben::String("total_size")), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(200);
  auto total_files = core_util__val_as_i64(core_util__entry_lookup(e1, ben::String("total_file_count")), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(201);
  auto snaps_cnt = core_util__val_as_i64(core_util__entry_lookup(e1, ben::String("snapshots_count")), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(202);
  int64_t raw_size = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(203);
  auto r2 = core_restic___run_restic_with_env(cfg, repo, pw, ben::make_arr_or_tup(ben::String("stats"), ben::String("--mode"), ben::String("restore-size"), ben::String("--json")));
  BEN_TRACE_LINE(204);
  if (static_cast<bool>(r2)) {
    auto e2 = core_util__json_object_entries(ben::or_else(r2, ben::String("{}")));
    raw_size = core_util__val_as_i64(core_util__entry_lookup(e2, ben::String("total_size")), static_cast<int64_t>(0LL));
    if ((total_files == static_cast<int64_t>(0LL))) {
      total_files = core_util__val_as_i64(core_util__entry_lookup(e2, ben::String("total_file_count")), static_cast<int64_t>(0LL));
    }
    if ((snaps_cnt == static_cast<int64_t>(0LL))) {
      snaps_cnt = core_util__val_as_i64(core_util__entry_lookup(e2, ben::String("snapshots_count")), static_cast<int64_t>(0LL));
    }
  }
  BEN_TRACE_LINE(211);
  auto st = CachedRepoStats{repo.id, ben::move(total_size), ben::move(total_files), ben::move(snaps_cnt), raw_size, core_util__now_ms()};
  BEN_TRACE_LINE(219);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(220);
  core_db__upsert_repo_stats(db, st);
  BEN_TRACE_LINE(221);
  sqlite__close(db);
  BEN_TRACE_LINE(222);
  return st;
}

ben::Result<ben::Array<SnapshotNode>, ProcessError> core_restic__ls_snapshot(const CairnConfig& cfg, const Repo& repo, const ben::String& snap_id, const ben::String& dir_path) {
  BEN_TRACE_FN("core_restic__ls_snapshot", "src/core_restic.ben", 224);
  BEN_TRACE_LINE(225);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(226);
  auto target_dir = dir_path.trim();
  BEN_TRACE_LINE(227);
  if (target_dir.empty()) {
    target_dir = ben::String("/");
  }
  BEN_TRACE_LINE(229);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, ben::make_arr_or_tup(ben::String("ls"), ben::String("--json"), snap_id, target_dir));
  BEN_TRACE_LINE(230);
  if ((!static_cast<bool>(res))) {
    return __ben_try_err((ben::String("restic ls failed for snapshot '") + ben::to_str(snap_id) + ben::String("'")));
  }
  BEN_TRACE_LINE(232);
  ben::Array<SnapshotNode> out;
  BEN_TRACE_LINE(233);
  { auto __ben_iter = ben::str_split(ben::or_else(res, ben::String("")), ben::String("\n"));
  for (const auto& ln : __ben_iter) {
    auto t = ln.trim();
    if ((t.empty() || (!ben::str_starts_with(t, ben::String("{"))))) {
      continue;
    }
    auto es = core_util__json_object_entries(t);
    auto st = core_util__val_as_str(core_util__entry_lookup(es, ben::String("struct_type")), ben::String(""));
    if ((st == ben::String("node"))) {
      auto nm = core_util__val_as_str(core_util__entry_lookup(es, ben::String("name")), ben::String(""));
      auto pth = core_util__val_as_str(core_util__entry_lookup(es, ben::String("path")), ben::String(""));
      auto tp = core_util__val_as_str(core_util__entry_lookup(es, ben::String("type")), ben::String("file"));
      auto sz = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("size")), static_cast<int64_t>(0LL));
      auto mt = core_util__val_as_str(core_util__entry_lookup(es, ben::String("mtime")), ben::String(""));
      if (((pth != target_dir) && (!nm.empty()))) {
        out.push_back(SnapshotNode{nm, pth, tp, sz, mt});
      }
    }
  } }
  BEN_TRACE_LINE(247);
  return out;
}

ben::Result<ben::Unit, ProcessError> core_restic__restore_snapshot(const CairnConfig& cfg, const Repo& repo, const ben::String& snap_id, const ben::String& target, const ben::Array<ben::String>& includes, const ben::String& trigger) {
  BEN_TRACE_FN("core_restic__restore_snapshot", "src/core_restic.ben", 249);
  BEN_TRACE_LINE(250);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(251);
  (void)(fs__mkdir_p(target));
  BEN_TRACE_LINE(252);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(253);
  auto op_id = core_db__start_operation(db, ben::String("restore"), repo.id, ben::String(""), snap_id, trigger);
  BEN_TRACE_LINE(254);
  ben::Array<ben::String> args = ben::make_arr_or_tup(ben::String("restore"), snap_id, ben::String("--target"), target);
  BEN_TRACE_LINE(255);
  { auto __ben_iter = includes;
  for (const auto& inc : __ben_iter) {
    if ((!inc.trim().empty())) {
      args.push_back(ben::String("--include"));
      args.push_back(inc.trim());
    }
  } }
  BEN_TRACE_LINE(259);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, args);
  BEN_TRACE_LINE(260);
  if (static_cast<bool>(res)) {
    core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("success"), snap_id, {}, {}, {}, {}, {}, {}, {}, {}, ben::or_else(res, ben::String("")), {}});
    sqlite__close(db);
    return ben::Unit{};
  }
  BEN_TRACE_LINE(264);
  auto err = ben::String("restic restore failed");
  BEN_TRACE_LINE(265);
  core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("error"), snap_id, {}, {}, {}, {}, {}, {}, static_cast<int64_t>(0LL), {}, err, err});
  BEN_TRACE_LINE(266);
  sqlite__close(db);
  BEN_TRACE_LINE(267);
  BEN_TRACE_LINE(267);
  return __ben_try_err(err);
}

ben::Result<ben::Unit, ProcessError> core_restic__forget_snapshot(const CairnConfig& cfg, const Repo& repo, const ben::String& snap_id, bool prune) {
  BEN_TRACE_FN("core_restic__forget_snapshot", "src/core_restic.ben", 269);
  BEN_TRACE_LINE(270);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(271);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(272);
  auto op_id = core_db__start_operation(db, ben::String("forget"), repo.id, ben::String(""), snap_id, ben::String("manual"));
  BEN_TRACE_LINE(273);
  ben::Array<ben::String> args = ben::make_arr_or_tup(ben::String("forget"), snap_id);
  BEN_TRACE_LINE(274);
  if (prune) {
    args.push_back(ben::String("--prune"));
  }
  BEN_TRACE_LINE(276);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, args);
  BEN_TRACE_LINE(277);
  if (static_cast<bool>(res)) {
    core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("success"), snap_id, {}, {}, {}, {}, {}, {}, {}, {}, ben::or_else(res, ben::String("")), {}});
    sqlite__close(db);
    (void)(core_restic__refresh_snapshots(cfg, repo));
    return ben::Unit{};
  }
  BEN_TRACE_LINE(282);
  auto err = ben::String("restic forget failed");
  BEN_TRACE_LINE(283);
  core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("error"), snap_id, {}, {}, {}, {}, {}, {}, static_cast<int64_t>(0LL), {}, err, err});
  BEN_TRACE_LINE(284);
  sqlite__close(db);
  BEN_TRACE_LINE(285);
  BEN_TRACE_LINE(285);
  return __ben_try_err(err);
}

ben::Result<ben::Unit, ProcessError> core_restic__forget_plan(const CairnConfig& cfg, const Repo& repo, const Plan& plan, const ben::String& trigger) {
  BEN_TRACE_FN("core_restic__forget_plan", "src/core_restic.ben", 287);
  BEN_TRACE_LINE(288);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(289);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(290);
  auto op_id = core_db__start_operation(db, ben::String("forget"), repo.id, plan.id, ben::String(""), trigger);
  BEN_TRACE_LINE(291);
  ben::Array<ben::String> args = ben::make_arr_or_tup(ben::String("forget"), ben::String("--tag"), (ben::String("cairn:plan:") + ben::to_str(plan.id)));
  BEN_TRACE_LINE(292);
  { auto __ben_iter = core_config__retention_to_restic_args(plan.retention);
  for (const auto& ra : __ben_iter) {
    args.push_back(ra);
  } }
  BEN_TRACE_LINE(294);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, args);
  BEN_TRACE_LINE(295);
  if (static_cast<bool>(res)) {
    core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("success"), {}, {}, {}, {}, {}, {}, {}, {}, {}, ben::or_else(res, ben::String("")), {}});
    sqlite__close(db);
    (void)(core_restic__refresh_snapshots(cfg, repo));
    return ben::Unit{};
  }
  BEN_TRACE_LINE(300);
  auto err = ben::String("restic forget failed");
  BEN_TRACE_LINE(301);
  core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("error"), {}, {}, {}, {}, {}, {}, {}, static_cast<int64_t>(0LL), {}, err, err});
  BEN_TRACE_LINE(302);
  sqlite__close(db);
  BEN_TRACE_LINE(303);
  BEN_TRACE_LINE(303);
  return __ben_try_err(err);
}

ben::Result<ben::Unit, ProcessError> core_restic__prune_repo(const CairnConfig& cfg, const Repo& repo, const ben::String& trigger) {
  BEN_TRACE_FN("core_restic__prune_repo", "src/core_restic.ben", 305);
  BEN_TRACE_LINE(306);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(307);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(308);
  auto op_id = core_db__start_operation(db, ben::String("prune"), repo.id, ben::String(""), ben::String(""), trigger);
  BEN_TRACE_LINE(309);
  ben::Array<ben::String> args = [&]() { auto _v0 = ben::String("prune"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(310);
  if ((!repo.prune_policy.max_unused.trim().empty())) {
    args.push_back(ben::String("--max-unused"));
    args.push_back(repo.prune_policy.max_unused.trim());
  }
  BEN_TRACE_LINE(313);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, args);
  BEN_TRACE_LINE(314);
  if (static_cast<bool>(res)) {
    core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("success"), {}, {}, {}, {}, {}, {}, {}, {}, {}, ben::or_else(res, ben::String("")), {}});
    sqlite__close(db);
    return ben::Unit{};
  }
  BEN_TRACE_LINE(318);
  auto err = ben::String("restic prune failed");
  BEN_TRACE_LINE(319);
  core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("error"), {}, {}, {}, {}, {}, {}, {}, static_cast<int64_t>(0LL), {}, err, err});
  BEN_TRACE_LINE(320);
  sqlite__close(db);
  BEN_TRACE_LINE(321);
  BEN_TRACE_LINE(321);
  return __ben_try_err(err);
}

ben::Result<ben::Unit, ProcessError> core_restic__check_repo(const CairnConfig& cfg, const Repo& repo, const ben::String& subset, const ben::String& trigger) {
  BEN_TRACE_FN("core_restic__check_repo", "src/core_restic.ben", 323);
  BEN_TRACE_LINE(324);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(325);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(326);
  auto op_id = core_db__start_operation(db, ben::String("check"), repo.id, ben::String(""), ben::String(""), trigger);
  BEN_TRACE_LINE(327);
  ben::Array<ben::String> args = [&]() { auto _v0 = ben::String("check"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(328);
  if ((!subset.trim().empty())) {
    args.push_back(ben::String("--read-data-subset"));
    args.push_back(subset.trim());
  }
  BEN_TRACE_LINE(331);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, args);
  BEN_TRACE_LINE(332);
  if (static_cast<bool>(res)) {
    core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("success"), {}, {}, {}, {}, {}, {}, {}, {}, {}, ben::or_else(res, ben::String("")), {}});
    sqlite__close(db);
    return ben::Unit{};
  }
  BEN_TRACE_LINE(336);
  auto err = ben::String("restic check failed");
  BEN_TRACE_LINE(337);
  core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("error"), {}, {}, {}, {}, {}, {}, {}, static_cast<int64_t>(0LL), {}, err, err});
  BEN_TRACE_LINE(338);
  sqlite__close(db);
  BEN_TRACE_LINE(339);
  BEN_TRACE_LINE(339);
  return __ben_try_err(err);
}

ben::Result<ben::Unit, ProcessError> core_restic__unlock_repo(const CairnConfig& cfg, const Repo& repo, const ben::String& trigger) {
  BEN_TRACE_FN("core_restic__unlock_repo", "src/core_restic.ben", 341);
  BEN_TRACE_LINE(342);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(343);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(344);
  auto op_id = core_db__start_operation(db, ben::String("unlock"), repo.id, ben::String(""), ben::String(""), trigger);
  BEN_TRACE_LINE(345);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, [&]() { auto _v0 = ben::String("unlock"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(346);
  if (static_cast<bool>(res)) {
    core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("success"), {}, {}, {}, {}, {}, {}, {}, {}, {}, ben::or_else(res, ben::String("")), {}});
    sqlite__close(db);
    return ben::Unit{};
  }
  BEN_TRACE_LINE(350);
  auto err = ben::String("restic unlock failed");
  BEN_TRACE_LINE(351);
  core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("error"), {}, {}, {}, {}, {}, {}, {}, static_cast<int64_t>(0LL), {}, err, err});
  BEN_TRACE_LINE(352);
  sqlite__close(db);
  BEN_TRACE_LINE(353);
  BEN_TRACE_LINE(353);
  return __ben_try_err(err);
}

ben::Result<ben::Array<ben::String>, ProcessError> core_restic__raw_command(const CairnConfig& cfg, const Repo& repo, const ben::Array<ben::String>& rest) {
  BEN_TRACE_FN("core_restic__raw_command", "src/core_restic.ben", 355);
  BEN_TRACE_LINE(356);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(357);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(358);
  auto op_id = core_db__start_operation(db, ben::String("custom"), repo.id, ben::String(""), ben::String(""), ben::String("cli"));
  BEN_TRACE_LINE(359);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, rest);
  BEN_TRACE_LINE(360);
  auto combined = ben::or_else(res, ben::String("")).trim();
  BEN_TRACE_LINE(361);
  auto code_s = ben::String("0");
  BEN_TRACE_LINE(362);
  auto st = ben::String("success");
  BEN_TRACE_LINE(363);
  if ((!static_cast<bool>(res))) {
    code_s = ben::String("1");
    st = ben::String("error");
  }
  BEN_TRACE_LINE(366);
  auto err_raw = ben::String("");
  BEN_TRACE_LINE(367);
  if ((!static_cast<bool>(res))) {
    err_raw = combined;
  }
  BEN_TRACE_LINE(369);
  core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::move(st), {}, {}, {}, {}, {}, {}, {}, {}, {}, combined, ben::move(err_raw)});
  BEN_TRACE_LINE(370);
  sqlite__close(db);
  BEN_TRACE_LINE(371);
  return ben::make_arr_or_tup(ben::move(code_s), ben::move(combined));
}

ben::Result<BackupOutcome, ProcessError> core_restic__run_plan(const CairnConfig& cfg, const Plan& plan, const ben::String& trigger, bool dry_run) {
  BEN_TRACE_FN("core_restic__run_plan", "src/core_restic.ben", 373);
  BEN_TRACE_LINE(374);
  auto repo_opt = core_config__find_repo(cfg, plan.repo_id);
  BEN_TRACE_LINE(375);
  if (repo_opt.is_none()) {
    return __ben_try_err((ben::String("Repository '") + ben::to_str(plan.repo_id) + ben::String("' not found")));
  }
  BEN_TRACE_LINE(377);
  auto repo = repo_opt.unwrap();
  BEN_TRACE_LINE(378);
  auto __try_pw = core_restic___require_pw(repo, ben::String(""));
  if (!__try_pw) return __ben_try_err(__try_pw.error());
  auto pw = ben::move(*__try_pw);
  BEN_TRACE_LINE(379);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(380);
  auto op_id = core_db__start_operation(db, ben::String("backup"), repo.id, plan.id, ben::String(""), trigger);
  BEN_TRACE_LINE(381);
  core_live__write_live(LiveOp{op_id, ben::String("backup"), repo.id, plan.id, trigger, core_live__current_pid(), core_util__now_ms(), {}, {}, {}, {}, {}, {}, ben::String("Scanning files")});
  BEN_TRACE_LINE(392);
  ben::Array<ben::String> args = ben::make_arr_or_tup(ben::String("backup"), ben::String("--json"));
  BEN_TRACE_LINE(393);
  if (dry_run) {
    args.push_back(ben::String("--dry-run"));
  }
  BEN_TRACE_LINE(395);
  if (plan.exclude_caches) {
    args.push_back(ben::String("--exclude-caches"));
  }
  BEN_TRACE_LINE(397);
  if (plan.one_file_system) {
    args.push_back(ben::String("--one-file-system"));
  }
  BEN_TRACE_LINE(399);
  args.push_back(ben::String("--tag"));
  BEN_TRACE_LINE(400);
  args.push_back((ben::String("cairn:plan:") + ben::to_str(plan.id)));
  BEN_TRACE_LINE(401);
  { auto __ben_iter = plan.tags;
  for (const auto& tg : __ben_iter) {
    if ((!tg.trim().empty())) {
      args.push_back(ben::String("--tag"));
      args.push_back(tg.trim());
    }
  } }
  BEN_TRACE_LINE(405);
  { auto __ben_iter = plan.excludes;
  for (const auto& ex : __ben_iter) {
    if ((!ex.trim().empty())) {
      args.push_back(ben::String("--exclude"));
      args.push_back(ex.trim());
    }
  } }
  BEN_TRACE_LINE(409);
  { auto __ben_iter = plan.paths;
  for (const auto& p : __ben_iter) {
    args.push_back(p);
  } }
  BEN_TRACE_LINE(412);
  auto res = core_restic___run_restic_with_env(cfg, repo, pw, args);
  BEN_TRACE_LINE(413);
  auto out_txt = ben::or_else(res, ben::String(""));
  BEN_TRACE_LINE(414);
  auto err_txt = ben::String("");
  BEN_TRACE_LINE(416);
  auto snap_id = ben::String("");
  BEN_TRACE_LINE(417);
  int64_t files_new = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(418);
  int64_t files_changed = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(419);
  int64_t files_unmod = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(420);
  int64_t total_files = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(421);
  int64_t bytes_added = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(422);
  int64_t total_bytes = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(423);
  auto summary_j = ben::String("");
  BEN_TRACE_LINE(425);
  { auto __ben_iter = ben::str_split(out_txt, ben::String("\n"));
  for (const auto& ln : __ben_iter) {
    auto t = ln.trim();
    if ((!ben::str_starts_with(t, ben::String("{")))) {
      continue;
    }
    auto es = core_util__json_object_entries(t);
    auto mt = core_util__val_as_str(core_util__entry_lookup(es, ben::String("message_type")), ben::String(""));
    if ((mt == ben::String("summary"))) {
      summary_j = t;
      snap_id = core_util__val_as_str(core_util__entry_lookup(es, ben::String("snapshot_id")), ben::String(""));
      files_new = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("files_new")), static_cast<int64_t>(0LL));
      files_changed = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("files_changed")), static_cast<int64_t>(0LL));
      files_unmod = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("files_unmodified")), static_cast<int64_t>(0LL));
      total_files = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("total_files_processed")), static_cast<int64_t>(0LL));
      bytes_added = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("data_added")), static_cast<int64_t>(0LL));
      total_bytes = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("total_bytes_processed")), static_cast<int64_t>(0LL));
    }
  } }
  BEN_TRACE_LINE(441);
  auto status = ben::String("success");
  BEN_TRACE_LINE(442);
  auto err_msg = ben::String("");
  BEN_TRACE_LINE(443);
  if ((!static_cast<bool>(res))) {
    status = ben::String("error");
    err_msg = err_txt.trim();
    if (err_msg.empty()) {
      err_msg = ben::String("restic backup failed");
    }
  }
  BEN_TRACE_LINE(449);
  int64_t pct_done = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(450);
  if (static_cast<bool>(res)) {
    pct_done = static_cast<int64_t>(100LL);
  }
  BEN_TRACE_LINE(452);
  core_db__finish_operation(db, OperationFinish{op_id, status, snap_id, files_new, files_changed, files_unmod, total_files, bytes_added, total_bytes, pct_done, ben::move(summary_j), (ben::to_str(out_txt) + ben::String("\n") + ben::to_str(err_txt)).trim(), err_msg});
  BEN_TRACE_LINE(467);
  sqlite__close(db);
  BEN_TRACE_LINE(468);
  if ((static_cast<bool>(res) && (!dry_run))) {
    (void)(core_restic__refresh_snapshots(cfg, repo));
  }
  BEN_TRACE_LINE(470);
  return BackupOutcome{ben::move(op_id), ben::move(status), ben::move(snap_id), files_new, files_changed, files_unmod, total_files, bytes_added, total_bytes, ben::move(err_msg)};
}

