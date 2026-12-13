#include "ben_common.hpp"

ben::String core_systemd__scheduler_backend_name() {
  BEN_TRACE_FN("core_systemd__scheduler_backend_name", "src/core_systemd.ben", 32);
  BEN_TRACE_LINE(33);
  return ben::String("systemd --user timers");
}

bool core_systemd___scheduler_disabled() {
  BEN_TRACE_FN("core_systemd___scheduler_disabled", "src/core_systemd.ben", 35);
  BEN_TRACE_LINE(36);
  if ((!ben::or_else(ben::env_get(ben::String("CAIRN_NO_SYSTEMCTL")), ben::String("")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(38);
  if ((!ben::or_else(ben::env_get(ben::String("CAIRN_SYSTEMD_DIR")), ben::String("")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(40);
  auto dbus = ben::or_else(ben::env_get(ben::String("DBUS_SESSION_BUS_ADDRESS")), ben::String(""));
  BEN_TRACE_LINE(41);
  return (dbus == ben::String("disabled:"));
}

ben::String core_systemd__cairn_bin_path() {
  BEN_TRACE_FN("core_systemd__cairn_bin_path", "src/core_systemd.ben", 43);
  BEN_TRACE_LINE(44);
  auto cb = ben::or_else(ben::env_get(ben::String("CAIRN_BIN")), ben::String(""));
  BEN_TRACE_LINE(45);
  if ((!cb.trim().empty())) {
    return cb.trim();
  }
  BEN_TRACE_LINE(47);
  return ben::String("cairn");
}

ben::String core_systemd__plan_unit_base(const ben::String& plan_id) {
  BEN_TRACE_FN("core_systemd__plan_unit_base", "src/core_systemd.ben", 49);
  BEN_TRACE_LINE(50);
  return (ben::String("cairn-plan-") + ben::to_str(plan_id));
}

ben::String core_systemd__prune_unit_base(const ben::String& repo_id) {
  BEN_TRACE_FN("core_systemd__prune_unit_base", "src/core_systemd.ben", 52);
  BEN_TRACE_LINE(53);
  return (ben::String("cairn-prune-") + ben::to_str(repo_id));
}

ben::String core_systemd__check_unit_base(const ben::String& repo_id) {
  BEN_TRACE_FN("core_systemd__check_unit_base", "src/core_systemd.ben", 55);
  BEN_TRACE_LINE(56);
  return (ben::String("cairn-check-") + ben::to_str(repo_id));
}

ben::String core_systemd__btrfs_unit_base(const ben::String& plan_id) {
  BEN_TRACE_FN("core_systemd__btrfs_unit_base", "src/core_systemd.ben", 58);
  BEN_TRACE_LINE(59);
  return (ben::String("cairn-btrfs-") + ben::to_str(plan_id));
}

ben::String core_systemd___service_unit(const ben::String& desc, const ben::String& exec_cmd) {
  BEN_TRACE_FN("core_systemd___service_unit", "src/core_systemd.ben", 61);
  BEN_TRACE_LINE(62);
  auto path_env = ben::or_else(ben::env_get(ben::String("PATH")), ben::String("/run/current-system/sw/bin:/usr/local/bin:/usr/bin:/bin"));
  BEN_TRACE_LINE(63);
  return (ben::String("[Unit]\nDescription=") + ben::to_str(desc) + ben::String("\nAfter=network-online.target\n\n[Service]\nType=oneshot\nEnvironment=PATH=") + ben::to_str(path_env) + ben::String("\nExecStart=") + ben::to_str(exec_cmd) + ben::String("\n\n[Install]\nWantedBy=default.target\n"));
}

ben::String core_systemd___timer_unit(const ben::String& desc, const ben::String& calendar, bool persistent, int64_t delay_sec) {
  BEN_TRACE_FN("core_systemd___timer_unit", "src/core_systemd.ben", 65);
  BEN_TRACE_LINE(66);
  auto p_str = ben::String("false");
  BEN_TRACE_LINE(67);
  if (persistent) {
    p_str = ben::String("true");
  }
  BEN_TRACE_LINE(69);
  auto r_line = ben::String("");
  BEN_TRACE_LINE(70);
  if ((delay_sec > static_cast<int64_t>(0LL))) {
    r_line = (ben::String("RandomizedDelaySec=") + ben::to_str(delay_sec) + ben::String("s\n"));
  }
  BEN_TRACE_LINE(72);
  return (ben::String("[Unit]\nDescription=") + ben::to_str(desc) + ben::String("\n\n[Timer]\nOnCalendar=") + ben::to_str(calendar) + ben::String("\nPersistent=") + ben::to_str(p_str) + ben::String("\n") + ben::to_str(r_line) + ben::String("\n[Install]\nWantedBy=timers.target\n"));
}

SyncReport core_systemd__sync_timers(const CairnConfig& cfg) {
  BEN_TRACE_FN("core_systemd__sync_timers", "src/core_systemd.ben", 74);
  BEN_TRACE_LINE(75);
  auto dir = core_paths__systemd_user_dir();
  BEN_TRACE_LINE(76);
  (void)(fs__mkdir_p(dir));
  BEN_TRACE_LINE(77);
  ben::Array<ben::String> desired_timers;
  BEN_TRACE_LINE(78);
  ben::Array<ben::String> enabled;
  BEN_TRACE_LINE(79);
  ben::Array<ben::String> removed;
  BEN_TRACE_LINE(80);
  ben::Array<ben::String> warnings;
  BEN_TRACE_LINE(81);
  auto bin = core_systemd__cairn_bin_path();
  BEN_TRACE_LINE(83);
  { auto __ben_iter = cfg.plans;
  for (const auto& p : __ben_iter) {
    auto cal = core_config__to_on_calendar(p.schedule);
    if (cal.empty()) {
      continue;
    }
    auto base = core_systemd__plan_unit_base(p.id);
    auto tname = (ben::to_str(base) + ben::String(".timer"));
    auto sname = (ben::to_str(base) + ben::String(".service"));
    desired_timers.push_back(tname);
    auto s_body = core_systemd___service_unit((ben::String("Cairn Backup: ") + ben::to_str(p.name)), (ben::to_str(bin) + ben::String(" run ") + ben::to_str(p.id) + ben::String(" --scheduled")));
    auto t_body = core_systemd___timer_unit((ben::String("Cairn Backup Timer: ") + ben::to_str(p.name)), cal, p.schedule.persistent, p.schedule.randomized_delay_sec);
    (void)(fs__write_text((ben::to_str(dir) + ben::String("/") + ben::to_str(sname)), s_body));
    (void)(fs__write_text((ben::to_str(dir) + ben::String("/") + ben::to_str(tname)), t_body));
    enabled.push_back(tname);
  } }
  BEN_TRACE_LINE(97);
  { auto __ben_iter = cfg.repos;
  for (const auto& r : __ben_iter) {
    if ((r.prune_policy.enabled && (!r.prune_policy.calendar.trim().empty()))) {
      auto base = core_systemd__prune_unit_base(r.id);
      auto tname = (ben::to_str(base) + ben::String(".timer"));
      auto sname = (ben::to_str(base) + ben::String(".service"));
      desired_timers.push_back(tname);
      auto s_body = core_systemd___service_unit((ben::String("Cairn Prune: ") + ben::to_str(r.name)), (ben::to_str(bin) + ben::String(" prune ") + ben::to_str(r.id) + ben::String(" --scheduled")));
      auto t_body = core_systemd___timer_unit((ben::String("Cairn Prune Timer: ") + ben::to_str(r.name)), r.prune_policy.calendar, true, static_cast<int64_t>(300LL));
      (void)(fs__write_text((ben::to_str(dir) + ben::String("/") + ben::to_str(sname)), s_body));
      (void)(fs__write_text((ben::to_str(dir) + ben::String("/") + ben::to_str(tname)), t_body));
      enabled.push_back(tname);
    }
    if ((r.check_policy.enabled && (!r.check_policy.calendar.trim().empty()))) {
      auto base = core_systemd__check_unit_base(r.id);
      auto tname = (ben::to_str(base) + ben::String(".timer"));
      auto sname = (ben::to_str(base) + ben::String(".service"));
      desired_timers.push_back(tname);
      auto sub_arg = ben::String("");
      if ((!r.check_policy.read_data_subset.trim().empty())) {
        sub_arg = (ben::String(" --read-data-subset ") + ben::to_str(r.check_policy.read_data_subset.trim()));
      }
      auto s_body = core_systemd___service_unit((ben::String("Cairn Check: ") + ben::to_str(r.name)), (ben::to_str(bin) + ben::String(" check ") + ben::to_str(r.id) + ben::String(" --scheduled") + ben::to_str(sub_arg)));
      auto t_body = core_systemd___timer_unit((ben::String("Cairn Check Timer: ") + ben::to_str(r.name)), r.check_policy.calendar, true, static_cast<int64_t>(300LL));
      (void)(fs__write_text((ben::to_str(dir) + ben::String("/") + ben::to_str(sname)), s_body));
      (void)(fs__write_text((ben::to_str(dir) + ben::String("/") + ben::to_str(tname)), t_body));
      enabled.push_back(tname);
    }
  } }
  BEN_TRACE_LINE(122);
  { auto __ben_iter = cfg.btrfs_plans;
  for (const auto& bp : __ben_iter) {
    auto cal = core_config__to_on_calendar(bp.schedule);
    if (cal.empty()) {
      continue;
    }
    auto base = core_systemd__btrfs_unit_base(bp.id);
    auto tname = (ben::to_str(base) + ben::String(".timer"));
    auto sname = (ben::to_str(base) + ben::String(".service"));
    desired_timers.push_back(tname);
    auto s_body = core_systemd___service_unit((ben::String("Cairn Btrfs Snapshot: ") + ben::to_str(bp.name)), (ben::to_str(bin) + ben::String(" btrfs snap ") + ben::to_str(bp.id) + ben::String(" --scheduled")));
    auto t_body = core_systemd___timer_unit((ben::String("Cairn Btrfs Timer: ") + ben::to_str(bp.name)), cal, bp.schedule.persistent, bp.schedule.randomized_delay_sec);
    (void)(fs__write_text((ben::to_str(dir) + ben::String("/") + ben::to_str(sname)), s_body));
    (void)(fs__write_text((ben::to_str(dir) + ben::String("/") + ben::to_str(tname)), t_body));
    enabled.push_back(tname);
  } }
  BEN_TRACE_LINE(136);
  { auto __ben_iter = fs__list_dir(dir);
  for (const auto& fname : __ben_iter) {
    if ((ben::str_starts_with(fname, ben::String("cairn-")) && ben::str_ends_with(fname, ben::String(".timer")))) {
      auto keep = false;
      { auto __ben_iter = desired_timers;
      for (const auto& dt : __ben_iter) {
        if ((dt == fname)) {
          keep = true;
          break;
        }
      } }
      if ((!keep)) {
        if ((!core_systemd___scheduler_disabled())) {
          (void)(process__run_cmd(ben::String("systemctl"), ben::make_arr_or_tup(ben::String("--user"), ben::String("disable"), ben::String("--now"), fname)));
        }
        (void)(fs__remove_file((ben::to_str(dir) + ben::String("/") + ben::to_str(fname))));
        auto sf = string__replace(fname, ben::make_arr_or_tup(ben::String(".timer"), ben::String(".service")));
        if (fs__path_exists((ben::to_str(dir) + ben::String("/") + ben::to_str(sf)))) {
          (void)(fs__remove_file((ben::to_str(dir) + ben::String("/") + ben::to_str(sf))));
        }
        removed.push_back(fname);
      }
    }
  } }
  BEN_TRACE_LINE(152);
  auto systemctl_used = false;
  BEN_TRACE_LINE(153);
  if (((!core_systemd___scheduler_disabled()) && (!process__which(ben::String("systemctl")).empty()))) {
    auto r_rl = process__run_cmd(ben::String("systemctl"), ben::make_arr_or_tup(ben::String("--user"), ben::String("daemon-reload")));
    if (static_cast<bool>(r_rl)) {
      systemctl_used = true;
      { auto __ben_iter = enabled;
      for (const auto& tname : __ben_iter) {
        auto r_en = process__run_cmd(ben::String("systemctl"), ben::make_arr_or_tup(ben::String("--user"), ben::String("enable"), ben::String("--now"), tname));
        if ((!static_cast<bool>(r_en))) {
          warnings.push_back((ben::String("Could not enable ") + ben::to_str(tname)));
        }
      } }
    } else {
      warnings.push_back(ben::String("systemctl --user daemon-reload unavailable"));
    }
  }
  BEN_TRACE_LINE(164);
  return SyncReport{ben::move(enabled), ben::move(removed), systemctl_used, ben::move(warnings)};
}

ben::Array<ben::String> core_systemd___query_active_units() {
  BEN_TRACE_FN("core_systemd___query_active_units", "src/core_systemd.ben", 171);
  BEN_TRACE_LINE(172);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(173);
  if ((core_systemd___scheduler_disabled() || process__which(ben::String("systemctl")).empty())) {
    return out;
  }
  BEN_TRACE_LINE(175);
  auto r = process__run_cmd(ben::String("systemctl"), ben::make_arr_or_tup(ben::String("--user"), ben::String("list-timers"), ben::String("--all"), ben::String("--no-pager"), ben::String("--plain")));
  BEN_TRACE_LINE(176);
  if (static_cast<bool>(r)) {
    { auto __ben_iter = ben::str_split(ben::or_else(r, ben::String("")), ben::String("\n"));
    for (const auto& ln : __ben_iter) {
      if (ben::contains_any(ln, ben::String("cairn-"))) {
        out.push_back(ln);
      }
    } }
  }
  BEN_TRACE_LINE(180);
  return out;
}

ben::Array<ben::String> core_systemd___unit_active_info(const ben::Array<ben::String>& lines, const ben::String& unit) {
  BEN_TRACE_FN("core_systemd___unit_active_info", "src/core_systemd.ben", 182);
  BEN_TRACE_LINE(183);
  { auto __ben_iter = lines;
  for (const auto& ln : __ben_iter) {
    if (ben::contains_any(ln, unit)) {
      auto parts = ben::str_split(ln, ben::String(" "));
      return ben::make_arr_or_tup(ben::String("1"), ben::String(""));
    }
  } }
  BEN_TRACE_LINE(188);
  return ben::make_arr_or_tup(ben::String("0"), ben::String(""));
}

ben::Array<TimerStatus> core_systemd__list_timer_statuses(const CairnConfig& cfg) {
  BEN_TRACE_FN("core_systemd__list_timer_statuses", "src/core_systemd.ben", 190);
  BEN_TRACE_LINE(191);
  ben::Array<TimerStatus> out;
  BEN_TRACE_LINE(192);
  auto dir = core_paths__systemd_user_dir();
  BEN_TRACE_LINE(193);
  auto active_lines = core_systemd___query_active_units();
  BEN_TRACE_LINE(195);
  { auto __ben_iter = cfg.plans;
  for (const auto& p : __ben_iter) {
    auto base = core_systemd__plan_unit_base(p.id);
    auto unit = (ben::to_str(base) + ben::String(".timer"));
    auto cal = core_config__to_on_calendar(p.schedule);
    auto en = (!cal.empty());
    auto tf = (ben::to_str(dir) + ben::String("/") + ben::to_str(unit));
    auto sf = (ben::to_str(dir) + ben::String("/") + ben::to_str(base) + ben::String(".service"));
    auto act = false;
    if ((en && fs__path_exists(tf))) {
      auto info = core_systemd___unit_active_info(active_lines, unit);
      if ((ben::get_idx<0>(info) == ben::String("1"))) {
        act = true;
      }
    }
    out.push_back(TimerStatus{unit, ben::String("plan"), p.id, p.name, cal, core_config__schedule_human_summary(p.schedule), en, act, ben::String(""), ben::String(""), p.schedule.persistent, tf, sf});
  } }
  BEN_TRACE_LINE(223);
  { auto __ben_iter = cfg.repos;
  for (const auto& r : __ben_iter) {
    if (r.prune_policy.enabled) {
      auto base = core_systemd__prune_unit_base(r.id);
      auto unit = (ben::to_str(base) + ben::String(".timer"));
      auto tf = (ben::to_str(dir) + ben::String("/") + ben::to_str(unit));
      auto sf = (ben::to_str(dir) + ben::String("/") + ben::to_str(base) + ben::String(".service"));
      auto info = core_systemd___unit_active_info(active_lines, unit);
      out.push_back(TimerStatus{unit, ben::String("prune"), r.id, (ben::to_str(r.name) + ben::String(" (Prune)")), r.prune_policy.calendar, (ben::String("Prune (") + ben::to_str(r.prune_policy.max_unused) + ben::String(" unused)")), true, (ben::get_idx<0>(info) == ben::String("1")), ben::String(""), ben::String(""), true, tf, sf});
    }
    if (r.check_policy.enabled) {
      auto base = core_systemd__check_unit_base(r.id);
      auto unit = (ben::to_str(base) + ben::String(".timer"));
      auto tf = (ben::to_str(dir) + ben::String("/") + ben::to_str(unit));
      auto sf = (ben::to_str(dir) + ben::String("/") + ben::to_str(base) + ben::String(".service"));
      auto info = core_systemd___unit_active_info(active_lines, unit);
      out.push_back(TimerStatus{unit, ben::String("check"), r.id, (ben::to_str(r.name) + ben::String(" (Check)")), r.check_policy.calendar, (ben::String("Check (") + ben::to_str(r.check_policy.read_data_subset) + ben::String(")")), true, (ben::get_idx<0>(info) == ben::String("1")), ben::String(""), ben::String(""), true, tf, sf});
    }
  } }
  BEN_TRACE_LINE(267);
  { auto __ben_iter = cfg.btrfs_plans;
  for (const auto& bp : __ben_iter) {
    auto base = core_systemd__btrfs_unit_base(bp.id);
    auto unit = (ben::to_str(base) + ben::String(".timer"));
    auto cal = core_config__to_on_calendar(bp.schedule);
    auto en = (!cal.empty());
    auto tf = (ben::to_str(dir) + ben::String("/") + ben::to_str(unit));
    auto sf = (ben::to_str(dir) + ben::String("/") + ben::to_str(base) + ben::String(".service"));
    auto info = core_systemd___unit_active_info(active_lines, unit);
    out.push_back(TimerStatus{unit, ben::String("btrfs"), bp.id, (ben::to_str(bp.name) + ben::String(" (Btrfs)")), cal, core_config__schedule_human_summary(bp.schedule), en, (en && (ben::get_idx<0>(info) == ben::String("1"))), ben::String(""), ben::String(""), bp.schedule.persistent, tf, sf});
  } }
  BEN_TRACE_LINE(291);
  return out;
}

ben::String core_systemd__read_unit_file(const ben::String& path) {
  BEN_TRACE_FN("core_systemd__read_unit_file", "src/core_systemd.ben", 293);
  BEN_TRACE_LINE(294);
  if ((path.empty() || (!fs__path_exists(path)))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(296);
  return ben::or_else(fs__read_text(path), ben::String(""));
}

