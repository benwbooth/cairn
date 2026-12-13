#include "ben_common.hpp"

int64_t core_live__current_pid() {
  BEN_TRACE_FN("core_live__current_pid", "src/core_live.ben", 27);
  BEN_TRACE_LINE(28);
  int64_t pid = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(29);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_getpid = ben::ffi_dlsym(h, ben::String("getpid"));
    if ((fn_getpid != static_cast<int64_t>(0LL))) {
      pid = ben::ffi_call0(fn_getpid);
    }
  }
  BEN_TRACE_LINE(34);
  return pid;
}

bool core_live__pid_alive(int64_t pid) {
  BEN_TRACE_FN("core_live__pid_alive", "src/core_live.ben", 36);
  BEN_TRACE_LINE(37);
  if ((pid <= static_cast<int64_t>(0LL))) {
    return false;
  }
  BEN_TRACE_LINE(39);
  if (fs__path_exists((ben::String("/proc/") + ben::to_str(pid)))) {
    return true;
  }
  BEN_TRACE_LINE(41);
  auto alive = false;
  BEN_TRACE_LINE(42);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_kill = ben::ffi_dlsym(h, ben::String("kill"));
    if ((fn_kill != static_cast<int64_t>(0LL))) {
      auto rc = ben::ffi_call2(fn_kill, pid, static_cast<int64_t>(0LL));
      alive = (rc == static_cast<int64_t>(0LL));
    }
  }
  BEN_TRACE_LINE(48);
  return alive;
}

ben::String core_live__live_file(int64_t op_id) {
  BEN_TRACE_FN("core_live__live_file", "src/core_live.ben", 50);
  BEN_TRACE_LINE(51);
  return (ben::to_str(core_paths__live_dir()) + ben::String("/") + ben::to_str(op_id) + ben::String(".json"));
}

ben::String core_live__encode_live(const LiveOp& op) {
  BEN_TRACE_FN("core_live__encode_live", "src/core_live.ben", 53);
  BEN_TRACE_LINE(54);
  return json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("op_id"), op.op_id), json__kv(ben::String("kind"), op.kind), json__kv(ben::String("repo_id"), op.repo_id), json__kv(ben::String("plan_id"), op.plan_id), json__kv(ben::String("trigger"), op.trigger), json__kv_int(ben::String("pid"), op.pid), json__kv_int(ben::String("started_at"), op.started_at), json__kv_int(ben::String("percent_done"), op.percent_done), json__kv_int(ben::String("files_done"), op.files_done), json__kv_int(ben::String("total_files"), op.total_files), json__kv_int(ben::String("bytes_done"), op.bytes_done), json__kv_int(ben::String("total_bytes"), op.total_bytes), json__kv(ben::String("current_file"), op.current_file), json__kv(ben::String("phase"), op.phase)));
}

void core_live__write_live(const LiveOp& op) {
  BEN_TRACE_FN("core_live__write_live", "src/core_live.ben", 71);
  BEN_TRACE_LINE(72);
  auto dir = core_paths__live_dir();
  BEN_TRACE_LINE(73);
  (void)(fs__mkdir_p(dir));
  BEN_TRACE_LINE(74);
  auto p = core_live__live_file(op.op_id);
  BEN_TRACE_LINE(75);
  auto tmp = (ben::to_str(p) + ben::String(".tmp"));
  BEN_TRACE_LINE(76);
  (void)(fs__write_text(tmp, core_live__encode_live(op)));
  BEN_TRACE_LINE(77);
  (void)(fs__move_path(tmp, p));
}

void core_live__remove_live(int64_t op_id) {
  BEN_TRACE_FN("core_live__remove_live", "src/core_live.ben", 79);
  BEN_TRACE_LINE(80);
  auto p = core_live__live_file(op_id);
  BEN_TRACE_LINE(81);
  if (fs__path_exists(p)) {
    (void)(fs__remove_file(p));
  }
}

ben::Array<LiveOp> core_live__list_live() {
  BEN_TRACE_FN("core_live__list_live", "src/core_live.ben", 84);
  BEN_TRACE_LINE(85);
  ben::Array<LiveOp> out;
  BEN_TRACE_LINE(86);
  auto dir = core_paths__live_dir();
  BEN_TRACE_LINE(87);
  if ((!fs__path_exists(dir))) {
    return out;
  }
  BEN_TRACE_LINE(89);
  { auto __ben_iter = fs__list_dir(dir);
  for (const auto& name : __ben_iter) {
    if ((!ben::str_ends_with(name, ben::String(".json")))) {
      continue;
    }
    auto fp = (ben::to_str(dir) + ben::String("/") + ben::to_str(name));
    auto raw = ben::or_else(fs__read_text(fp), ben::String(""));
    if (raw.trim().empty()) {
      continue;
    }
    auto es = core_util__json_object_entries(raw);
    auto op_id = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("op_id")), static_cast<int64_t>(0LL));
    auto pid = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("pid")), static_cast<int64_t>(0LL));
    if (((pid > static_cast<int64_t>(0LL)) && (!core_live__pid_alive(pid)))) {
      (void)(fs__remove_file(fp));
      continue;
    }
    if ((op_id > static_cast<int64_t>(0LL))) {
      out.push_back(LiveOp{op_id, core_util__val_as_str(core_util__entry_lookup(es, ben::String("kind")), ben::String("backup")), core_util__val_as_str(core_util__entry_lookup(es, ben::String("repo_id")), ben::String("")), core_util__val_as_str(core_util__entry_lookup(es, ben::String("plan_id")), ben::String("")), core_util__val_as_str(core_util__entry_lookup(es, ben::String("trigger")), ben::String("manual")), pid, core_util__val_as_i64(core_util__entry_lookup(es, ben::String("started_at")), static_cast<int64_t>(0LL)), core_util__val_as_i64(core_util__entry_lookup(es, ben::String("percent_done")), static_cast<int64_t>(0LL)), core_util__val_as_i64(core_util__entry_lookup(es, ben::String("files_done")), static_cast<int64_t>(0LL)), core_util__val_as_i64(core_util__entry_lookup(es, ben::String("total_files")), static_cast<int64_t>(0LL)), core_util__val_as_i64(core_util__entry_lookup(es, ben::String("bytes_done")), static_cast<int64_t>(0LL)), core_util__val_as_i64(core_util__entry_lookup(es, ben::String("total_bytes")), static_cast<int64_t>(0LL)), core_util__val_as_str(core_util__entry_lookup(es, ben::String("current_file")), ben::String("")), core_util__val_as_str(core_util__entry_lookup(es, ben::String("phase")), ben::String("Working"))});
    }
  } }
  BEN_TRACE_LINE(119);
  return out;
}

bool core_live__cancel_op(int64_t op_id) {
  BEN_TRACE_FN("core_live__cancel_op", "src/core_live.ben", 121);
  BEN_TRACE_LINE(122);
  { auto __ben_iter = core_live__list_live();
  for (const auto& op : __ben_iter) {
    if (((op.op_id == op_id) && (op.pid > static_cast<int64_t>(0LL)))) {
      {
        auto h = ben::ffi_dlopen(ben::String(""));
        auto fn_kill = ben::ffi_dlsym(h, ben::String("kill"));
        if ((fn_kill != static_cast<int64_t>(0LL))) {
          (void)(ben::ffi_call2(fn_kill, op.pid, static_cast<int64_t>(15LL)));
        }
      }
      core_live__remove_live(op_id);
      return true;
    }
  } }
  BEN_TRACE_LINE(131);
  return false;
}

