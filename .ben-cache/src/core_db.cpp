#include "ben_common.hpp"

void core_db___migrate(const Db& db) {
  BEN_TRACE_FN("core_db___migrate", "src/core_db.ben", 86);
  BEN_TRACE_LINE(87);
  (void)(sqlite__exec(db, ben::String("PRAGMA journal_mode=WAL; PRAGMA busy_timeout=5000; PRAGMA synchronous=NORMAL;")));
  BEN_TRACE_LINE(88);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS operations (id INTEGER PRIMARY KEY AUTOINCREMENT, kind TEXT NOT NULL, repo_id TEXT NOT NULL, plan_id TEXT, snapshot_id TEXT, trigger_src TEXT NOT NULL DEFAULT 'manual', status TEXT NOT NULL DEFAULT 'running', started_at INTEGER NOT NULL, finished_at INTEGER, pid INTEGER NOT NULL DEFAULT 0, files_new INTEGER NOT NULL DEFAULT 0, files_changed INTEGER NOT NULL DEFAULT 0, files_unmodified INTEGER NOT NULL DEFAULT 0, total_files INTEGER NOT NULL DEFAULT 0, bytes_added INTEGER NOT NULL DEFAULT 0, total_bytes INTEGER NOT NULL DEFAULT 0, percent_done REAL NOT NULL DEFAULT 0.0, summary_json TEXT NOT NULL DEFAULT '', log_text TEXT NOT NULL DEFAULT '', error_message TEXT NOT NULL DEFAULT '');")));
  BEN_TRACE_LINE(89);
  (void)(sqlite__exec(db, ben::String("CREATE INDEX IF NOT EXISTS idx_ops_started ON operations(started_at DESC);")));
  BEN_TRACE_LINE(90);
  (void)(sqlite__exec(db, ben::String("CREATE INDEX IF NOT EXISTS idx_ops_repo ON operations(repo_id, started_at DESC);")));
  BEN_TRACE_LINE(91);
  (void)(sqlite__exec(db, ben::String("CREATE INDEX IF NOT EXISTS idx_ops_plan ON operations(plan_id, started_at DESC);")));
  BEN_TRACE_LINE(92);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS snapshots_cache (repo_id TEXT NOT NULL, snapshot_id TEXT NOT NULL, short_id TEXT NOT NULL, time TEXT NOT NULL, hostname TEXT NOT NULL DEFAULT '', username TEXT NOT NULL DEFAULT '', paths_json TEXT NOT NULL DEFAULT '[]', tags_json TEXT NOT NULL DEFAULT '[]', plan_id TEXT, total_files INTEGER NOT NULL DEFAULT 0, total_bytes INTEGER NOT NULL DEFAULT 0, bytes_added INTEGER NOT NULL DEFAULT 0, PRIMARY KEY (repo_id, snapshot_id));")));
  BEN_TRACE_LINE(93);
  (void)(sqlite__exec(db, ben::String("CREATE INDEX IF NOT EXISTS idx_snaps_repo_time ON snapshots_cache(repo_id, time DESC);")));
  BEN_TRACE_LINE(94);
  (void)(sqlite__exec(db, ben::String("CREATE TABLE IF NOT EXISTS repo_stats_cache (repo_id TEXT PRIMARY KEY, total_size INTEGER NOT NULL DEFAULT 0, total_file_count INTEGER NOT NULL DEFAULT 0, snapshots_count INTEGER NOT NULL DEFAULT 0, raw_size INTEGER NOT NULL DEFAULT 0, updated_at INTEGER NOT NULL DEFAULT 0);")));
}

Db core_db__open_db() {
  BEN_TRACE_FN("core_db__open_db", "src/core_db.ben", 96);
  BEN_TRACE_LINE(97);
  auto p = core_paths__cairn_db_path();
  BEN_TRACE_LINE(98);
  core_paths__ensure_parent(p);
  BEN_TRACE_LINE(99);
  auto db = sqlite__open(p);
  BEN_TRACE_LINE(100);
  if (sqlite__is_open(db)) {
    core_db___migrate(db);
  }
  BEN_TRACE_LINE(102);
  return db;
}

ben::String core_db___col(const ben::Array<ben::String>& row, int64_t idx) {
  BEN_TRACE_FN("core_db___col", "src/core_db.ben", 104);
  BEN_TRACE_LINE(105);
  if (((idx >= static_cast<int64_t>(0LL)) && (idx < __ben_field_or_len(row)))) {
    return row[idx];
  }
  BEN_TRACE_LINE(107);
  return ben::String("");
}

int64_t core_db___col_i64(const ben::Array<ben::String>& row, int64_t idx) {
  BEN_TRACE_FN("core_db___col_i64", "src/core_db.ben", 109);
  BEN_TRACE_LINE(110);
  return ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(core_db___col(row, idx))), static_cast<int64_t>(0LL));
}

ben::String core_db___sql_clean(const ben::String& s) {
  BEN_TRACE_FN("core_db___sql_clean", "src/core_db.ben", 112);
  BEN_TRACE_LINE(114);
  return string__replace(string__replace(string__replace(s, ben::make_arr_or_tup(ben::String("\t"), ben::String(" "))), ben::make_arr_or_tup(ben::String("\n"), ben::String("\\n"))), ben::make_arr_or_tup(ben::String("\r"), ben::String("")));
}

ben::String core_db___sql_unclean(const ben::String& s) {
  BEN_TRACE_FN("core_db___sql_unclean", "src/core_db.ben", 116);
  BEN_TRACE_LINE(117);
  return string__replace(s, ben::make_arr_or_tup(ben::String("\\n"), ben::String("\n")));
}

void core_db__reap_stale_running(const Db& db) {
  BEN_TRACE_FN("core_db__reap_stale_running", "src/core_db.ben", 119);
  BEN_TRACE_LINE(120);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(122);
  auto rows = sqlite__query(db, ben::String("SELECT id, pid FROM operations WHERE status = 'running'"));
  BEN_TRACE_LINE(123);
  auto now = core_util__now_ms();
  BEN_TRACE_LINE(124);
  { auto __ben_iter = rows;
  for (const auto& row : __ben_iter) {
    auto id = core_db___col_i64(row, static_cast<int64_t>(0LL));
    auto pid = core_db___col_i64(row, static_cast<int64_t>(1LL));
    if (((id > static_cast<int64_t>(0LL)) && (!core_live__pid_alive(pid)))) {
      (void)(sqlite__exec(db, (ben::String("UPDATE operations SET status='error', finished_at=") + ben::to_str(now) + ben::String(", error_message=CASE WHEN error_message='' THEN 'Interrupted before completion' ELSE error_message END WHERE id=") + ben::to_str(id))));
      core_live__remove_live(id);
    }
  } }
}

int64_t core_db__start_operation(const Db& db, const ben::String& kind, const ben::String& repo_id, const ben::String& plan_id, const ben::String& snapshot_id, const ben::String& trigger) {
  BEN_TRACE_FN("core_db__start_operation", "src/core_db.ben", 131);
  BEN_TRACE_LINE(132);
  if ((!sqlite__is_open(db))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(134);
  auto now = core_util__now_ms();
  BEN_TRACE_LINE(135);
  auto pid = core_live__current_pid();
  BEN_TRACE_LINE(136);
  auto pid_sql = ben::String("NULL");
  BEN_TRACE_LINE(137);
  if ((!plan_id.empty())) {
    pid_sql = sqlite__sql_quote(plan_id);
  }
  BEN_TRACE_LINE(139);
  auto sid_sql = ben::String("NULL");
  BEN_TRACE_LINE(140);
  if ((!snapshot_id.empty())) {
    sid_sql = sqlite__sql_quote(snapshot_id);
  }
  BEN_TRACE_LINE(142);
  (void)(sqlite__exec(db, (ben::String("INSERT INTO operations (kind, repo_id, plan_id, snapshot_id, trigger_src, status, started_at, pid) VALUES (") + ben::to_str(sqlite__sql_quote(kind)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(repo_id)) + ben::String(", ") + ben::to_str(pid_sql) + ben::String(", ") + ben::to_str(sid_sql) + ben::String(", ") + ben::to_str(sqlite__sql_quote(trigger)) + ben::String(", 'running', ") + ben::to_str(now) + ben::String(", ") + ben::to_str(pid) + ben::String(")"))));
  BEN_TRACE_LINE(143);
  auto rows = sqlite__query(db, ben::String("SELECT last_insert_rowid()"));
  BEN_TRACE_LINE(144);
  if (rows.empty()) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(146);
  return core_db___col_i64(ben::get_idx<0>(rows), static_cast<int64_t>(0LL));
}

void core_db__finish_operation(const Db& db, const OperationFinish& rec) {
  BEN_TRACE_FN("core_db__finish_operation", "src/core_db.ben", 148);
  BEN_TRACE_LINE(149);
  if (((!sqlite__is_open(db)) || (rec.op_id <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(151);
  auto now = core_util__now_ms();
  BEN_TRACE_LINE(152);
  auto sid_sql = ben::String("snapshot_id");
  BEN_TRACE_LINE(153);
  if ((!rec.snapshot_id.empty())) {
    sid_sql = sqlite__sql_quote(rec.snapshot_id);
  }
  BEN_TRACE_LINE(155);
  (void)(sqlite__exec(db, (ben::String("UPDATE operations SET status=") + ben::to_str(sqlite__sql_quote(ben::RsValue::field_or_status(rec))) + ben::String(", finished_at=") + ben::to_str(now) + ben::String(", snapshot_id=") + ben::to_str(sid_sql) + ben::String(", files_new=") + ben::to_str(rec.files_new) + ben::String(", files_changed=") + ben::to_str(rec.files_changed) + ben::String(", files_unmodified=") + ben::to_str(rec.files_unmodified) + ben::String(", total_files=") + ben::to_str(rec.total_files) + ben::String(", bytes_added=") + ben::to_str(rec.bytes_added) + ben::String(", total_bytes=") + ben::to_str(rec.total_bytes) + ben::String(", percent_done=") + ben::to_str(rec.percent_done) + ben::String(", summary_json=") + ben::to_str(sqlite__sql_quote(core_db___sql_clean(rec.summary_json))) + ben::String(", log_text=") + ben::to_str(sqlite__sql_quote(core_db___sql_clean(rec.log_text))) + ben::String(", error_message=") + ben::to_str(sqlite__sql_quote(core_db___sql_clean(rec.error_message))) + ben::String(" WHERE id=") + ben::to_str(rec.op_id))));
  BEN_TRACE_LINE(156);
  core_live__remove_live(rec.op_id);
}

OperationRecord core_db___row_to_op(const ben::Array<ben::String>& row) {
  BEN_TRACE_FN("core_db___row_to_op", "src/core_db.ben", 158);
  BEN_TRACE_LINE(159);
  return OperationRecord{core_db___col_i64(row, static_cast<int64_t>(0LL)), core_db___col(row, static_cast<int64_t>(1LL)), core_db___col(row, static_cast<int64_t>(2LL)), core_db___col(row, static_cast<int64_t>(3LL)), core_db___col(row, static_cast<int64_t>(4LL)), core_db___col(row, static_cast<int64_t>(5LL)), core_db___col(row, static_cast<int64_t>(6LL)), core_db___col_i64(row, static_cast<int64_t>(7LL)), core_db___col_i64(row, static_cast<int64_t>(8LL)), core_db___col_i64(row, static_cast<int64_t>(9LL)), core_db___col_i64(row, static_cast<int64_t>(10LL)), core_db___col_i64(row, static_cast<int64_t>(11LL)), core_db___col_i64(row, static_cast<int64_t>(12LL)), core_db___col_i64(row, static_cast<int64_t>(13LL)), core_db___col_i64(row, static_cast<int64_t>(14LL)), core_db___col_i64(row, static_cast<int64_t>(15LL)), core_db___col_i64(row, static_cast<int64_t>(16LL)), core_db___sql_unclean(core_db___col(row, static_cast<int64_t>(17LL))), core_db___sql_unclean(core_db___col(row, static_cast<int64_t>(18LL))), core_db___sql_unclean(core_db___col(row, static_cast<int64_t>(19LL)))};
}

ben::Array<OperationRecord> core_db__list_operations(const Db& db, const ben::String& repo_id, const ben::String& plan_id, int64_t limit) {
  BEN_TRACE_FN("core_db__list_operations", "src/core_db.ben", 182);
  BEN_TRACE_LINE(183);
  ben::Array<OperationRecord> out;
  BEN_TRACE_LINE(184);
  if ((!sqlite__is_open(db))) {
    return out;
  }
  BEN_TRACE_LINE(186);
  core_db__reap_stale_running(db);
  BEN_TRACE_LINE(187);
  auto lim = core_util__clamp_i64(limit, static_cast<int64_t>(1LL), static_cast<int64_t>(500LL));
  BEN_TRACE_LINE(188);
  auto sql = ben::String("SELECT id, kind, repo_id, COALESCE(plan_id,''), COALESCE(snapshot_id,''), trigger_src, status, started_at, COALESCE(finished_at,0), pid, files_new, files_changed, files_unmodified, total_files, bytes_added, total_bytes, CAST(percent_done AS INTEGER), summary_json, log_text, error_message FROM operations WHERE 1=1");
  BEN_TRACE_LINE(189);
  if ((!repo_id.empty())) {
    sql += (ben::String(" AND repo_id=") + ben::to_str(sqlite__sql_quote(repo_id)));
  }
  BEN_TRACE_LINE(191);
  if ((!plan_id.empty())) {
    sql += (ben::String(" AND plan_id=") + ben::to_str(sqlite__sql_quote(plan_id)));
  }
  BEN_TRACE_LINE(193);
  sql += (ben::String(" ORDER BY started_at DESC LIMIT ") + ben::to_str(lim));
  BEN_TRACE_LINE(194);
  { auto __ben_iter = sqlite__query(db, sql);
  for (const auto& row : __ben_iter) {
    if ((__ben_field_or_len(row) >= static_cast<int64_t>(7LL))) {
      out.push_back(core_db___row_to_op(row));
    }
  } }
  BEN_TRACE_LINE(197);
  return out;
}

ben::Option<OperationRecord> core_db__last_plan_backup(const Db& db, const ben::String& plan_id) {
  BEN_TRACE_FN("core_db__last_plan_backup", "src/core_db.ben", 199);
  BEN_TRACE_LINE(200);
  if (((!sqlite__is_open(db)) || plan_id.empty())) {
    return ben::None;
  }
  BEN_TRACE_LINE(202);
  auto sql = (ben::String("SELECT id, kind, repo_id, COALESCE(plan_id,''), COALESCE(snapshot_id,''), trigger_src, status, started_at, COALESCE(finished_at,0), pid, files_new, files_changed, files_unmodified, total_files, bytes_added, total_bytes, CAST(percent_done AS INTEGER), summary_json, log_text, error_message FROM operations WHERE plan_id=") + ben::to_str(sqlite__sql_quote(plan_id)) + ben::String(" AND kind='backup' ORDER BY started_at DESC LIMIT 1"));
  BEN_TRACE_LINE(203);
  auto rows = sqlite__query(db, sql);
  BEN_TRACE_LINE(204);
  if (rows.empty()) {
    return ben::None;
  }
  BEN_TRACE_LINE(206);
  return ben::some(core_db___row_to_op(ben::get_idx<0>(rows)));
}

void core_db__delete_operation(const Db& db, int64_t id) {
  BEN_TRACE_FN("core_db__delete_operation", "src/core_db.ben", 208);
  BEN_TRACE_LINE(209);
  if (sqlite__is_open(db)) {
    (void)(sqlite__exec(db, (ben::String("DELETE FROM operations WHERE id=") + ben::to_str(id))));
  }
}

int64_t core_db__clear_errors(const Db& db) {
  BEN_TRACE_FN("core_db__clear_errors", "src/core_db.ben", 212);
  BEN_TRACE_LINE(213);
  if ((!sqlite__is_open(db))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(215);
  auto rows = sqlite__query(db, ben::String("SELECT COUNT(*) FROM operations WHERE status IN ('error','warning','cancelled')"));
  BEN_TRACE_LINE(216);
  int64_t n = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(217);
  if ((!rows.empty())) {
    n = core_db___col_i64(ben::get_idx<0>(rows), static_cast<int64_t>(0LL));
  }
  BEN_TRACE_LINE(219);
  (void)(sqlite__exec(db, ben::String("DELETE FROM operations WHERE status IN ('error','warning','cancelled')")));
  BEN_TRACE_LINE(220);
  return n;
}

int64_t core_db__clear_operations(const Db& db) {
  BEN_TRACE_FN("core_db__clear_operations", "src/core_db.ben", 222);
  BEN_TRACE_LINE(223);
  if ((!sqlite__is_open(db))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(225);
  auto rows = sqlite__query(db, ben::String("SELECT COUNT(*) FROM operations WHERE status != 'running'"));
  BEN_TRACE_LINE(226);
  int64_t n = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(227);
  if ((!rows.empty())) {
    n = core_db___col_i64(ben::get_idx<0>(rows), static_cast<int64_t>(0LL));
  }
  BEN_TRACE_LINE(229);
  (void)(sqlite__exec(db, ben::String("DELETE FROM operations WHERE status != 'running'")));
  BEN_TRACE_LINE(230);
  return n;
}

void core_db__replace_snapshots(const Db& db, const ben::String& repo_id, const ben::Array<CachedSnapshot>& snaps) {
  BEN_TRACE_FN("core_db__replace_snapshots", "src/core_db.ben", 232);
  BEN_TRACE_LINE(233);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(235);
  (void)(sqlite__exec(db, (ben::String("DELETE FROM snapshots_cache WHERE repo_id=") + ben::to_str(sqlite__sql_quote(repo_id)))));
  BEN_TRACE_LINE(236);
  { auto __ben_iter = snaps;
  for (const auto& s : __ben_iter) {
    auto pj = core_util__json_str_arr(s.paths);
    auto tj = core_util__json_str_arr(s.tags);
    auto pid_sql = ben::String("NULL");
    if ((!s.plan_id.empty())) {
      pid_sql = sqlite__sql_quote(s.plan_id);
    }
    (void)(sqlite__exec(db, (ben::String("INSERT OR REPLACE INTO snapshots_cache (repo_id, snapshot_id, short_id, time, hostname, username, paths_json, tags_json, plan_id, total_files, total_bytes, bytes_added) VALUES (") + ben::to_str(sqlite__sql_quote(repo_id)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(s.snapshot_id)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(s.short_id)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(s.time)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(s.hostname)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(s.username)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(pj)) + ben::String(", ") + ben::to_str(sqlite__sql_quote(tj)) + ben::String(", ") + ben::to_str(pid_sql) + ben::String(", ") + ben::to_str(s.total_files) + ben::String(", ") + ben::to_str(s.total_bytes) + ben::String(", ") + ben::to_str(s.bytes_added) + ben::String(")"))));
  } }
}

ben::Array<CachedSnapshot> core_db__list_cached_snapshots(const Db& db, const ben::String& repo_id, const ben::String& plan_id) {
  BEN_TRACE_FN("core_db__list_cached_snapshots", "src/core_db.ben", 244);
  BEN_TRACE_LINE(245);
  ben::Array<CachedSnapshot> out;
  BEN_TRACE_LINE(246);
  if ((!sqlite__is_open(db))) {
    return out;
  }
  BEN_TRACE_LINE(248);
  auto sql = ben::String("SELECT repo_id, snapshot_id, short_id, time, hostname, username, paths_json, tags_json, COALESCE(plan_id,''), total_files, total_bytes, bytes_added FROM snapshots_cache WHERE 1=1");
  BEN_TRACE_LINE(249);
  if ((!repo_id.empty())) {
    sql += (ben::String(" AND repo_id=") + ben::to_str(sqlite__sql_quote(repo_id)));
  }
  BEN_TRACE_LINE(251);
  if ((!plan_id.empty())) {
    sql += (ben::String(" AND plan_id=") + ben::to_str(sqlite__sql_quote(plan_id)));
  }
  BEN_TRACE_LINE(253);
  sql += ben::String(" ORDER BY time DESC");
  BEN_TRACE_LINE(254);
  { auto __ben_iter = sqlite__query(db, sql);
  for (const auto& row : __ben_iter) {
    if ((__ben_field_or_len(row) >= static_cast<int64_t>(8LL))) {
      out.push_back(CachedSnapshot{core_db___col(row, static_cast<int64_t>(0LL)), core_db___col(row, static_cast<int64_t>(1LL)), core_db___col(row, static_cast<int64_t>(2LL)), core_db___col(row, static_cast<int64_t>(3LL)), core_db___col(row, static_cast<int64_t>(4LL)), core_db___col(row, static_cast<int64_t>(5LL)), core_util__json_array_strings(core_db___col(row, static_cast<int64_t>(6LL))), core_util__json_array_strings(core_db___col(row, static_cast<int64_t>(7LL))), core_db___col(row, static_cast<int64_t>(8LL)), core_db___col_i64(row, static_cast<int64_t>(9LL)), core_db___col_i64(row, static_cast<int64_t>(10LL)), core_db___col_i64(row, static_cast<int64_t>(11LL))});
    }
  } }
  BEN_TRACE_LINE(270);
  return out;
}

void core_db__upsert_repo_stats(const Db& db, const CachedRepoStats& st) {
  BEN_TRACE_FN("core_db__upsert_repo_stats", "src/core_db.ben", 272);
  BEN_TRACE_LINE(273);
  if ((!sqlite__is_open(db))) {
    return;
  }
  BEN_TRACE_LINE(275);
  (void)(sqlite__exec(db, (ben::String("INSERT OR REPLACE INTO repo_stats_cache (repo_id, total_size, total_file_count, snapshots_count, raw_size, updated_at) VALUES (") + ben::to_str(sqlite__sql_quote(st.repo_id)) + ben::String(", ") + ben::to_str(st.total_size) + ben::String(", ") + ben::to_str(st.total_file_count) + ben::String(", ") + ben::to_str(st.snapshots_count) + ben::String(", ") + ben::to_str(st.raw_size) + ben::String(", ") + ben::to_str(st.updated_at) + ben::String(")"))));
}

ben::Option<CachedRepoStats> core_db__get_repo_stats(const Db& db, const ben::String& repo_id) {
  BEN_TRACE_FN("core_db__get_repo_stats", "src/core_db.ben", 277);
  BEN_TRACE_LINE(278);
  if (((!sqlite__is_open(db)) || repo_id.empty())) {
    return ben::None;
  }
  BEN_TRACE_LINE(280);
  auto rows = sqlite__query(db, (ben::String("SELECT repo_id, total_size, total_file_count, snapshots_count, raw_size, updated_at FROM repo_stats_cache WHERE repo_id=") + ben::to_str(sqlite__sql_quote(repo_id)) + ben::String(" LIMIT 1")));
  BEN_TRACE_LINE(281);
  if (rows.empty()) {
    return ben::None;
  }
  BEN_TRACE_LINE(283);
  auto r = ben::get_idx<0>(rows);
  BEN_TRACE_LINE(284);
  return ben::some(CachedRepoStats{core_db___col(r, static_cast<int64_t>(0LL)), core_db___col_i64(r, static_cast<int64_t>(1LL)), core_db___col_i64(r, static_cast<int64_t>(2LL)), core_db___col_i64(r, static_cast<int64_t>(3LL)), core_db___col_i64(r, static_cast<int64_t>(4LL)), core_db___col_i64(r, static_cast<int64_t>(5LL))});
}

void core_db__delete_repo_cache(const Db& db, const ben::String& repo_id) {
  BEN_TRACE_FN("core_db__delete_repo_cache", "src/core_db.ben", 293);
  BEN_TRACE_LINE(294);
  if (sqlite__is_open(db)) {
    (void)(sqlite__exec(db, (ben::String("DELETE FROM snapshots_cache WHERE repo_id=") + ben::to_str(sqlite__sql_quote(repo_id)))));
    (void)(sqlite__exec(db, (ben::String("DELETE FROM repo_stats_cache WHERE repo_id=") + ben::to_str(sqlite__sql_quote(repo_id)))));
  }
}

ben::String core_db___cap_first(const ben::String& s) {
  BEN_TRACE_FN("core_db___cap_first", "src/core_db.ben", 298);
  BEN_TRACE_LINE(299);
  if (s.empty()) {
    return ben::String("");
  }
  BEN_TRACE_LINE(301);
  auto b0 = ben::str_byte_at(s, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(302);
  if (((b0 >= static_cast<int64_t>(97LL)) && (b0 <= static_cast<int64_t>(122LL)))) {
    return (ben::to_str(ben::str_from_byte((b0 - static_cast<int64_t>(32LL)))) + ben::to_str(ben::ben_slice(s, static_cast<int64_t>(1LL), static_cast<int64_t>(s.size()))));
  }
  BEN_TRACE_LINE(304);
  return s;
}

CairnStats core_db__cairn_load_stats() {
  BEN_TRACE_FN("core_db__cairn_load_stats", "src/core_db.ben", 306);
  BEN_TRACE_LINE(307);
  auto has_db = fs__path_exists(core_paths__cairn_db_path());
  BEN_TRACE_LINE(308);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(309);
  int64_t total_bytes = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(310);
  int64_t snap_cnt = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(311);
  ben::Array<ActivityItem> acts;
  BEN_TRACE_LINE(312);
  int64_t errs = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(313);
  if (sqlite__is_open(db)) {
    auto srows = sqlite__query(db, ben::String("SELECT COALESCE(SUM(total_size),0), COALESCE(SUM(snapshots_count),0) FROM repo_stats_cache"));
    if ((!srows.empty())) {
      total_bytes = core_db___col_i64(ben::get_idx<0>(srows), static_cast<int64_t>(0LL));
      snap_cnt = core_db___col_i64(ben::get_idx<0>(srows), static_cast<int64_t>(1LL));
    }
    auto crows = sqlite__query(db, ben::String("SELECT COUNT(*) FROM snapshots_cache"));
    if ((!crows.empty())) {
      auto cached_cnt = core_db___col_i64(ben::get_idx<0>(crows), static_cast<int64_t>(0LL));
      if ((cached_cnt > static_cast<int64_t>(0LL))) {
        snap_cnt = ben::move(cached_cnt);
      }
    }
    auto ops = core_db__list_operations(db, ben::String(""), ben::String(""), static_cast<int64_t>(20LL));
    { auto __ben_iter = ops;
    for (const auto& op : __ben_iter) {
      if ((ben::RsValue::field_or_status(op) == ben::String("error"))) {
        errs += static_cast<int64_t>(1LL);
      }
      if ((__ben_field_or_len(acts) < static_cast<int64_t>(8LL))) {
        auto delta = ben::String("");
        if ((op.bytes_added > static_cast<int64_t>(0LL))) {
          delta = (ben::String("+") + ben::to_str(core_util__human_bytes(op.bytes_added)));
        }
        auto tgt = op.repo_id;
        if ((!op.plan_id.empty())) {
          tgt = op.plan_id;
        }
        acts.push_back(ActivityItem{core_db___cap_first(op.kind), tgt, delta, core_util__fmt_rel_ms(op.started_at), (ben::RsValue::field_or_status(op) != ben::String("error"))});
      }
    } }
    sqlite__close(db);
  }
  BEN_TRACE_LINE(342);
  return CairnStats{core_util__human_bytes(total_bytes), total_bytes, snap_cnt, (errs == static_cast<int64_t>(0LL)), errs, ben::move(has_db), ben::move(acts)};
}

