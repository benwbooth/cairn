#include "ben_common.hpp"

ben::String core_btrfs__btrfs_binary() {
  BEN_TRACE_FN("core_btrfs__btrfs_binary", "src/core_btrfs.ben", 28);
  BEN_TRACE_LINE(29);
  auto ov = ben::or_else(ben::env_get(ben::String("CAIRN_BTRFS")), ben::String(""));
  BEN_TRACE_LINE(30);
  if ((!ov.trim().empty())) {
    return ov.trim();
  }
  BEN_TRACE_LINE(32);
  auto w = process__which(ben::String("btrfs"));
  BEN_TRACE_LINE(33);
  if ((!w.empty())) {
    return w;
  }
  BEN_TRACE_LINE(35);
  return ben::String("btrfs");
}

ben::String core_btrfs__btrfs_version() {
  BEN_TRACE_FN("core_btrfs__btrfs_version", "src/core_btrfs.ben", 37);
  BEN_TRACE_LINE(38);
  auto r = process__run_cmd(core_btrfs__btrfs_binary(), [&]() { auto _v0 = ben::String("--version"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(39);
  if ((!static_cast<bool>(r))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(41);
  auto lines = ben::str_split(ben::or_else(r, ben::String("")), ben::String("\n"));
  BEN_TRACE_LINE(42);
  if (lines.empty()) {
    return ben::String("");
  }
  BEN_TRACE_LINE(44);
  return ben::get_idx<0>(lines).trim();
}

ben::String core_btrfs___unescape_mount(const ben::String& s) {
  BEN_TRACE_FN("core_btrfs___unescape_mount", "src/core_btrfs.ben", 46);
  BEN_TRACE_LINE(47);
  return string__replace(string__replace(string__replace(string__replace(s, ben::make_arr_or_tup(ben::String("\\040"), ben::String(" "))), ben::make_arr_or_tup(ben::String("\\011"), ben::String("\t"))), ben::make_arr_or_tup(ben::String("\\012"), ben::String("\n"))), ben::make_arr_or_tup(ben::String("\\134"), ben::String("\\")));
}

ben::Array<BtrfsMount> core_btrfs__detect_mounts() {
  BEN_TRACE_FN("core_btrfs__detect_mounts", "src/core_btrfs.ben", 49);
  BEN_TRACE_LINE(50);
  ben::Array<BtrfsMount> out;
  BEN_TRACE_LINE(51);
  if ((!fs__path_exists(ben::String("/proc/mounts")))) {
    return out;
  }
  BEN_TRACE_LINE(53);
  auto raw = ben::or_else(fs__read_text(ben::String("/proc/mounts")), ben::String(""));
  BEN_TRACE_LINE(54);
  ben::Array<ben::String> seen;
  BEN_TRACE_LINE(55);
  { auto __ben_iter = ben::str_split(raw, ben::String("\n"));
  for (const auto& ln : __ben_iter) {
    auto parts = ben::str_split(ln, ben::String(" "));
    if (((__ben_field_or_len(parts) < static_cast<int64_t>(4LL)) || (ben::get_idx<2>(parts) != ben::String("btrfs")))) {
      continue;
    }
    auto mp = core_btrfs___unescape_mount(ben::get_idx<1>(parts));
    if ((ben::str_starts_with(mp, ben::String("/nix/store")) || ben::str_starts_with(mp, ben::String("/run/")))) {
      continue;
    }
    auto dup = false;
    { auto __ben_iter = seen;
    for (const auto& s : __ben_iter) {
      if ((s == mp)) {
        dup = true;
        break;
      }
    } }
    if (dup) {
      continue;
    }
    seen.push_back(mp);
    auto subvol = ben::String("/");
    { auto __ben_iter = ben::str_split(ben::get_idx<3>(parts), ben::String(","));
    for (const auto& opt : __ben_iter) {
      if (ben::str_starts_with(opt, ben::String("subvol="))) {
        subvol = ben::ben_slice(opt, static_cast<int64_t>(7LL), static_cast<int64_t>(opt.size()));
        break;
      }
    } }
    out.push_back(BtrfsMount{ben::get_idx<0>(parts), mp, subvol});
  } }
  BEN_TRACE_LINE(80);
  return out;
}

BtrfsOverview core_btrfs__overview() {
  BEN_TRACE_FN("core_btrfs__overview", "src/core_btrfs.ben", 82);
  BEN_TRACE_LINE(83);
  auto ver = core_btrfs__btrfs_version();
  BEN_TRACE_LINE(84);
  auto mounts = core_btrfs__detect_mounts();
  BEN_TRACE_LINE(85);
  return BtrfsOverview{((!ver.empty()) && (!mounts.empty())), ver, mounts};
}

ben::Result<ben::String, ProcessError> core_btrfs___run_btrfs(bool use_pkexec, const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("core_btrfs___run_btrfs", "src/core_btrfs.ben", 91);
  BEN_TRACE_LINE(92);
  if (use_pkexec) {
    ben::Array<ben::String> pa = [&]() { auto _v0 = core_btrfs__btrfs_binary(); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
    { auto __ben_iter = args;
    for (const auto& a : __ben_iter) {
      pa.push_back(a);
    } }
    return process__run_cmd(ben::String("pkexec"), pa);
  }
  BEN_TRACE_LINE(97);
  return process__run_cmd(core_btrfs__btrfs_binary(), args);
}

ben::Array<BtrfsSnapshot> core_btrfs__list_snapshots(const BtrfsPlan& plan) {
  BEN_TRACE_FN("core_btrfs__list_snapshots", "src/core_btrfs.ben", 99);
  BEN_TRACE_LINE(100);
  ben::Array<BtrfsSnapshot> out;
  BEN_TRACE_LINE(101);
  auto dir = plan.snapshot_dir;
  BEN_TRACE_LINE(102);
  if ((dir.empty() || (!fs__path_exists(dir)))) {
    return out;
  }
  BEN_TRACE_LINE(104);
  auto pfx = (ben::to_str(plan.id) + ben::String("-"));
  BEN_TRACE_LINE(105);
  ben::Array<ben::String> names;
  BEN_TRACE_LINE(106);
  { auto __ben_iter = fs__list_dir(dir);
  for (const auto& nm : __ben_iter) {
    if (ben::str_starts_with(nm, pfx)) {
      names.push_back(nm);
    }
  } }
  BEN_TRACE_LINE(110);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(111);
  while ((i < __ben_field_or_len(names))) {
    auto j = (i + static_cast<int64_t>(1LL));
    while ((j < __ben_field_or_len(names))) {
      if ((names[j] > names[i])) {
        auto tmp = names[i];
        names.set(i, names[j]);
        names.set(j, tmp);
      }
      j += static_cast<int64_t>(1LL);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(120);
  { auto __ben_iter = names;
  for (const auto& nm : __ben_iter) {
    out.push_back(BtrfsSnapshot{plan.id, nm, (ben::to_str(dir) + ben::String("/") + ben::to_str(nm)), nm, plan.read_only});
  } }
  BEN_TRACE_LINE(128);
  return out;
}

ben::Result<ben::Unit, ProcessError> core_btrfs__delete_snapshot(const BtrfsPlan& plan, const ben::String& snap_name) {
  BEN_TRACE_FN("core_btrfs__delete_snapshot", "src/core_btrfs.ben", 130);
  BEN_TRACE_LINE(131);
  auto sp = (ben::to_str(plan.snapshot_dir) + ben::String("/") + ben::to_str(snap_name));
  BEN_TRACE_LINE(132);
  (void)((core_btrfs___run_btrfs(plan.use_pkexec, ben::make_arr_or_tup(ben::String("subvolume"), ben::String("delete"), ben::move(sp)))).unwrap());
  BEN_TRACE_LINE(133);
  return ben::Unit{};
}

int64_t core_btrfs__apply_retention(const BtrfsPlan& plan) {
  BEN_TRACE_FN("core_btrfs__apply_retention", "src/core_btrfs.ben", 135);
  BEN_TRACE_LINE(136);
  auto snaps = core_btrfs__list_snapshots(plan);
  BEN_TRACE_LINE(137);
  auto keep_n = plan.keep_last;
  BEN_TRACE_LINE(138);
  if ((keep_n <= static_cast<int64_t>(0LL))) {
    keep_n = static_cast<int64_t>(5LL);
  }
  BEN_TRACE_LINE(140);
  int64_t removed = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(141);
  auto i = ben::move(keep_n);
  BEN_TRACE_LINE(142);
  while ((i < __ben_field_or_len(snaps))) {
    auto r = core_btrfs__delete_snapshot(plan, snaps[i].name);
    if (static_cast<bool>(r)) {
      removed += static_cast<int64_t>(1LL);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(147);
  return removed;
}

ben::Result<BtrfsSnapshot, ProcessError> core_btrfs__take_snapshot(const CairnConfig& cfg, const BtrfsPlan& plan, const ben::String& trigger) {
  BEN_TRACE_FN("core_btrfs__take_snapshot", "src/core_btrfs.ben", 149);
  BEN_TRACE_LINE(150);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(151);
  auto op_id = core_db__start_operation(db, ben::String("btrfs_snapshot"), (ben::String("btrfs:") + ben::to_str(plan.id)), plan.id, ben::String(""), trigger);
  BEN_TRACE_LINE(152);
  auto stamp = core_util__fmt_utc_stamp(core_util__now_secs(), ben::String("%Y%m%d-%H%M%S"));
  BEN_TRACE_LINE(153);
  auto snap_name = (ben::to_str(plan.id) + ben::String("-") + ben::to_str(stamp));
  BEN_TRACE_LINE(154);
  auto dest = plan.snapshot_dir;
  BEN_TRACE_LINE(155);
  if ((!fs__path_exists(dest))) {
    if (plan.use_pkexec) {
      (void)(process__run_cmd(ben::String("pkexec"), ben::make_arr_or_tup(ben::String("mkdir"), ben::String("-p"), dest)));
    } else {
      (void)(fs__mkdir_p(dest));
    }
  }
  BEN_TRACE_LINE(160);
  auto snap_path = (ben::to_str(dest) + ben::String("/") + ben::to_str(snap_name));
  BEN_TRACE_LINE(161);
  ben::Array<ben::String> args = ben::make_arr_or_tup(ben::String("subvolume"), ben::String("snapshot"));
  BEN_TRACE_LINE(162);
  if (plan.read_only) {
    args.push_back(ben::String("-r"));
  }
  BEN_TRACE_LINE(164);
  args.push_back(plan.source_subvolume);
  BEN_TRACE_LINE(165);
  args.push_back(snap_path);
  BEN_TRACE_LINE(166);
  auto res = core_btrfs___run_btrfs(plan.use_pkexec, args);
  BEN_TRACE_LINE(167);
  if (static_cast<bool>(res)) {
    auto pruned = core_btrfs__apply_retention(plan);
    auto log_txt = (ben::String("Created Btrfs snapshot ") + ben::to_str(snap_path));
    if ((pruned > static_cast<int64_t>(0LL))) {
      log_txt += (ben::String("\nRetention removed ") + ben::to_str(pruned) + ben::String(" older snapshot(s)."));
    }
    core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("success"), snap_name, {}, {}, {}, {}, {}, {}, {}, {}, ben::move(log_txt), {}});
    sqlite__close(db);
    return BtrfsSnapshot{plan.id, ben::move(snap_name), ben::move(snap_path), core_util__fmt_iso_now(), plan.read_only};
  }
  BEN_TRACE_LINE(186);
  auto err_msg = ben::String("btrfs snapshot failed");
  BEN_TRACE_LINE(187);
  core_db__finish_operation(db, OperationFinish{ben::move(op_id), ben::String("error"), {}, {}, {}, {}, {}, {}, {}, static_cast<int64_t>(0LL), {}, err_msg, err_msg});
  BEN_TRACE_LINE(194);
  sqlite__close(db);
  BEN_TRACE_LINE(195);
  BEN_TRACE_LINE(195);
  return __ben_try_err(err_msg);
}

ben::Result<ben::Unit, ProcessError> core_btrfs__restore_files(const BtrfsPlan& plan, const ben::String& snap_name, const ben::String& target, const ben::Array<ben::String>& rel_paths) {
  BEN_TRACE_FN("core_btrfs__restore_files", "src/core_btrfs.ben", 197);
  BEN_TRACE_LINE(198);
  auto snap_root = (ben::to_str(plan.snapshot_dir) + ben::String("/") + ben::to_str(snap_name));
  BEN_TRACE_LINE(199);
  (void)(fs__mkdir_p(target));
  BEN_TRACE_LINE(200);
  if (rel_paths.empty()) {
    (void)((process__run_cmd(ben::String("cp"), ben::make_arr_or_tup(ben::String("-a"), ben::String("--reflink=auto"), (ben::to_str(snap_root) + ben::String("/.")), target))).unwrap());
    return ben::Unit{};
  }
  BEN_TRACE_LINE(203);
  { auto __ben_iter = rel_paths;
  for (const auto& rp : __ben_iter) {
    auto clean = string__strip_prefix(rp.trim(), ben::String("/"));
    auto src = (ben::to_str(snap_root) + ben::String("/") + ben::to_str(clean));
    auto dst = (ben::to_str(target) + ben::String("/") + ben::to_str(clean));
    (void)(fs__mkdir_p(fs__parent_dir(dst)));
    (void)((process__run_cmd(ben::String("cp"), ben::make_arr_or_tup(ben::String("-a"), ben::String("--reflink=auto"), src, dst))).unwrap());
  } }
  BEN_TRACE_LINE(209);
  return ben::Unit{};
}

