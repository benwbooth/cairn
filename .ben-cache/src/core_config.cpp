#include "ben_common.hpp"

ben::Array<ExcludePreset> core_config__exclude_presets() {
  BEN_TRACE_FN("core_config__exclude_presets", "src/core_config.ben", 110);
  BEN_TRACE_LINE(111);
  return ben::make_arr_or_tup(ExcludePreset{ben::String("Caches & temp files"), ben::String("Browser/user caches, thumbnails, and temporary files"), ben::make_arr_or_tup(ben::String("**/.cache/**"), ben::String("**/Cache/**"), ben::String("**/cache2/**"), ben::String("**/*.tmp"), ben::String("**/*~"))}, ExcludePreset{ben::String("Developer build artifacts"), ben::String("Rust target/, Node node_modules/, Python __pycache__, build/"), ben::make_arr_or_tup(ben::String("**/target/**"), ben::String("**/node_modules/**"), ben::String("**/__pycache__/**"), ben::String("**/.venv/**"), ben::String("**/dist/**"), ben::String("**/.direnv/**"))}, ExcludePreset{ben::String("Trash & OS metadata"), ben::String("Desktop Trash, .DS_Store, Thumbs.db"), ben::make_arr_or_tup(ben::String("**/.local/share/Trash/**"), ben::String("**/.Trash/**"), ben::String("**/.DS_Store"), ben::String("**/Thumbs.db"))}, ExcludePreset{ben::String("Containers & VM images"), ben::String("Docker/Podman overlay, libvirt/QEMU disks, Steam games"), ben::make_arr_or_tup(ben::String("**/.local/share/containers/**"), ben::String("**/.local/share/Steam/**"), ben::String("**/*.qcow2"), ben::String("**/*.vmdk"), ben::String("**/*.iso"))});
}

ben::String core_config___pad2(int64_t n) {
  BEN_TRACE_FN("core_config___pad2", "src/core_config.ben", 118);
  BEN_TRACE_LINE(119);
  if ((n < static_cast<int64_t>(10LL))) {
    return (ben::String("0") + ben::to_str(n));
  }
  BEN_TRACE_LINE(121);
  return ben::to_str(n);
}

ben::Array<int64_t> core_config___parse_hhmm(const ben::String& s) {
  BEN_TRACE_FN("core_config___parse_hhmm", "src/core_config.ben", 123);
  BEN_TRACE_LINE(124);
  auto parts = ben::str_split(s.trim(), ben::String(":"));
  BEN_TRACE_LINE(125);
  int64_t h = static_cast<int64_t>(2LL);
  BEN_TRACE_LINE(126);
  int64_t m = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(127);
  if (((__ben_field_or_len(parts) >= static_cast<int64_t>(1LL)) && (!ben::get_idx<0>(parts).empty()))) {
    h = core_util__clamp_i64(ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::get_idx<0>(parts))), static_cast<int64_t>(2LL)), static_cast<int64_t>(0LL), static_cast<int64_t>(23LL));
  }
  BEN_TRACE_LINE(129);
  if (((__ben_field_or_len(parts) >= static_cast<int64_t>(2LL)) && (!ben::get_idx<1>(parts).empty()))) {
    m = core_util__clamp_i64(ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::get_idx<1>(parts))), static_cast<int64_t>(0LL)), static_cast<int64_t>(0LL), static_cast<int64_t>(59LL));
  }
  BEN_TRACE_LINE(131);
  return ben::make_arr_or_tup(h, m);
}

ben::String core_config___norm_weekday(const ben::String& s) {
  BEN_TRACE_FN("core_config___norm_weekday", "src/core_config.ben", 133);
  BEN_TRACE_LINE(134);
  auto low = string__to_ascii_lower(s.trim());
  BEN_TRACE_LINE(135);
  if (ben::str_starts_with(low, ben::String("mon"))) {
    return ben::String("Mon");
  }
  BEN_TRACE_LINE(137);
  if (ben::str_starts_with(low, ben::String("tue"))) {
    return ben::String("Tue");
  }
  BEN_TRACE_LINE(139);
  if (ben::str_starts_with(low, ben::String("wed"))) {
    return ben::String("Wed");
  }
  BEN_TRACE_LINE(141);
  if (ben::str_starts_with(low, ben::String("thu"))) {
    return ben::String("Thu");
  }
  BEN_TRACE_LINE(143);
  if (ben::str_starts_with(low, ben::String("fri"))) {
    return ben::String("Fri");
  }
  BEN_TRACE_LINE(145);
  if (ben::str_starts_with(low, ben::String("sat"))) {
    return ben::String("Sat");
  }
  BEN_TRACE_LINE(147);
  return ben::String("Sun");
}

ben::String core_config__to_on_calendar(const Schedule& s) {
  BEN_TRACE_FN("core_config__to_on_calendar", "src/core_config.ben", 149);
  BEN_TRACE_LINE(150);
  if (((!s.enabled) || (s.preset == ben::String("manual")))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(152);
  auto hm = core_config___parse_hhmm(s.time);
  BEN_TRACE_LINE(153);
  auto hh = core_config___pad2(ben::get_idx<0>(hm));
  BEN_TRACE_LINE(154);
  auto mm = core_config___pad2(ben::get_idx<1>(hm));
  BEN_TRACE_LINE(155);
  if ((s.preset == ben::String("hourly"))) {
    return ben::String("hourly");
  }
  BEN_TRACE_LINE(157);
  if ((s.preset == ben::String("daily"))) {
    return (ben::String("*-*-* ") + ben::to_str(hh) + ben::String(":") + ben::to_str(mm) + ben::String(":00"));
  }
  BEN_TRACE_LINE(159);
  if ((s.preset == ben::String("weekly"))) {
    auto wd = core_config___norm_weekday(s.weekday);
    return (ben::to_str(wd) + ben::String(" *-*-* ") + ben::to_str(hh) + ben::String(":") + ben::to_str(mm) + ben::String(":00"));
  }
  BEN_TRACE_LINE(162);
  if ((s.preset == ben::String("monthly"))) {
    auto dom = core_config___pad2(core_util__clamp_i64(s.day_of_month, static_cast<int64_t>(1LL), static_cast<int64_t>(28LL)));
    return (ben::String("*-*-") + ben::to_str(dom) + ben::String(" ") + ben::to_str(hh) + ben::String(":") + ben::to_str(mm) + ben::String(":00"));
  }
  BEN_TRACE_LINE(165);
  if ((s.preset == ben::String("interval"))) {
    auto hrs = core_util__clamp_i64(s.interval_hours, static_cast<int64_t>(1LL), static_cast<int64_t>(24LL));
    if ((hrs == static_cast<int64_t>(1LL))) {
      return ben::String("hourly");
    }
    return (ben::String("*-*-* 00/") + ben::to_str(hrs) + ben::String(":00:00"));
  }
  BEN_TRACE_LINE(170);
  if ((s.preset == ben::String("calendar"))) {
    return s.on_calendar.trim();
  }
  BEN_TRACE_LINE(172);
  return ben::String("");
}

ben::String core_config__schedule_human_summary(const Schedule& s) {
  BEN_TRACE_FN("core_config__schedule_human_summary", "src/core_config.ben", 174);
  BEN_TRACE_LINE(175);
  if (((!s.enabled) || (s.preset == ben::String("manual")))) {
    return ben::String("Manual only");
  }
  BEN_TRACE_LINE(177);
  auto hm = core_config___parse_hhmm(s.time);
  BEN_TRACE_LINE(178);
  auto tstr = (ben::to_str(core_config___pad2(ben::get_idx<0>(hm))) + ben::String(":") + ben::to_str(core_config___pad2(ben::get_idx<1>(hm))));
  BEN_TRACE_LINE(179);
  if ((s.preset == ben::String("hourly"))) {
    return ben::String("Every hour");
  }
  BEN_TRACE_LINE(181);
  if ((s.preset == ben::String("daily"))) {
    return (ben::String("Daily at ") + ben::to_str(tstr));
  }
  BEN_TRACE_LINE(183);
  if ((s.preset == ben::String("weekly"))) {
    return (ben::String("Weekly on ") + ben::to_str(core_config___norm_weekday(s.weekday)) + ben::String(" at ") + ben::to_str(tstr));
  }
  BEN_TRACE_LINE(185);
  if ((s.preset == ben::String("monthly"))) {
    return (ben::String("Monthly (day ") + ben::to_str(core_util__clamp_i64(s.day_of_month, static_cast<int64_t>(1LL), static_cast<int64_t>(28LL))) + ben::String(") at ") + ben::to_str(tstr));
  }
  BEN_TRACE_LINE(187);
  if ((s.preset == ben::String("interval"))) {
    return (ben::String("Every ") + ben::to_str(core_util__clamp_i64(s.interval_hours, static_cast<int64_t>(1LL), static_cast<int64_t>(24LL))) + ben::String("h"));
  }
  BEN_TRACE_LINE(189);
  if ((s.preset == ben::String("calendar"))) {
    if (s.on_calendar.trim().empty()) {
      return ben::String("Custom schedule");
    }
    return s.on_calendar.trim();
  }
  BEN_TRACE_LINE(193);
  return ben::String("Manual only");
}

ben::Array<ben::String> core_config__retention_to_restic_args(const Retention& r) {
  BEN_TRACE_FN("core_config__retention_to_restic_args", "src/core_config.ben", 195);
  BEN_TRACE_LINE(196);
  ben::Array<ben::String> args;
  BEN_TRACE_LINE(197);
  if ((r.keep_last > static_cast<int64_t>(0LL))) {
    args.push_back(ben::String("--keep-last"));
    args.push_back(ben::to_str(r.keep_last));
  }
  BEN_TRACE_LINE(200);
  if ((r.keep_hourly > static_cast<int64_t>(0LL))) {
    args.push_back(ben::String("--keep-hourly"));
    args.push_back(ben::to_str(r.keep_hourly));
  }
  BEN_TRACE_LINE(203);
  if ((r.keep_daily > static_cast<int64_t>(0LL))) {
    args.push_back(ben::String("--keep-daily"));
    args.push_back(ben::to_str(r.keep_daily));
  }
  BEN_TRACE_LINE(206);
  if ((r.keep_weekly > static_cast<int64_t>(0LL))) {
    args.push_back(ben::String("--keep-weekly"));
    args.push_back(ben::to_str(r.keep_weekly));
  }
  BEN_TRACE_LINE(209);
  if ((r.keep_monthly > static_cast<int64_t>(0LL))) {
    args.push_back(ben::String("--keep-monthly"));
    args.push_back(ben::to_str(r.keep_monthly));
  }
  BEN_TRACE_LINE(212);
  if ((r.keep_yearly > static_cast<int64_t>(0LL))) {
    args.push_back(ben::String("--keep-yearly"));
    args.push_back(ben::to_str(r.keep_yearly));
  }
  BEN_TRACE_LINE(215);
  auto kw = r.keep_within.trim();
  BEN_TRACE_LINE(216);
  if ((!kw.empty())) {
    args.push_back(ben::String("--keep-within"));
    args.push_back(ben::move(kw));
  }
  BEN_TRACE_LINE(219);
  if (r.prune_after_forget) {
    args.push_back(ben::String("--prune"));
  }
  BEN_TRACE_LINE(221);
  return args;
}

ben::String core_config__retention_human_summary(const Retention& r) {
  BEN_TRACE_FN("core_config__retention_human_summary", "src/core_config.ben", 223);
  BEN_TRACE_LINE(224);
  ben::Array<ben::String> parts;
  BEN_TRACE_LINE(225);
  if ((r.keep_last > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(r.keep_last) + ben::String(" last")));
  }
  BEN_TRACE_LINE(227);
  if ((r.keep_hourly > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(r.keep_hourly) + ben::String(" hourly")));
  }
  BEN_TRACE_LINE(229);
  if ((r.keep_daily > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(r.keep_daily) + ben::String(" daily")));
  }
  BEN_TRACE_LINE(231);
  if ((r.keep_weekly > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(r.keep_weekly) + ben::String(" weekly")));
  }
  BEN_TRACE_LINE(233);
  if ((r.keep_monthly > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(r.keep_monthly) + ben::String(" monthly")));
  }
  BEN_TRACE_LINE(235);
  if ((r.keep_yearly > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(r.keep_yearly) + ben::String(" yearly")));
  }
  BEN_TRACE_LINE(237);
  if ((!r.keep_within.trim().empty())) {
    parts.push_back((ben::String("within ") + ben::to_str(r.keep_within.trim())));
  }
  BEN_TRACE_LINE(239);
  if (parts.empty()) {
    return ben::String("Keep all snapshots");
  }
  BEN_TRACE_LINE(241);
  return (ben::String("Keep ") + ben::to_str(string__join(parts, ben::String(", "))));
}

ben::String core_config__btrfs_retention_summary(const BtrfsPlan& bp) {
  BEN_TRACE_FN("core_config__btrfs_retention_summary", "src/core_config.ben", 243);
  BEN_TRACE_LINE(244);
  ben::Array<ben::String> parts;
  BEN_TRACE_LINE(245);
  if ((bp.keep_last > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(bp.keep_last) + ben::String(" last")));
  }
  BEN_TRACE_LINE(247);
  if ((bp.keep_hourly > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(bp.keep_hourly) + ben::String(" hourly")));
  }
  BEN_TRACE_LINE(249);
  if ((bp.keep_daily > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(bp.keep_daily) + ben::String(" daily")));
  }
  BEN_TRACE_LINE(251);
  if ((bp.keep_weekly > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(bp.keep_weekly) + ben::String(" weekly")));
  }
  BEN_TRACE_LINE(253);
  if ((bp.keep_monthly > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::to_str(bp.keep_monthly) + ben::String(" monthly")));
  }
  BEN_TRACE_LINE(255);
  if (parts.empty()) {
    return ben::String("Keep all snapshots");
  }
  BEN_TRACE_LINE(257);
  return (ben::String("Keep ") + ben::to_str(string__join(parts, ben::String(", "))));
}

Repo core_config__normalize_repo(const Repo& r_in) {
  BEN_TRACE_FN("core_config__normalize_repo", "src/core_config.ben", 259);
  BEN_TRACE_LINE(260);
  auto r = r_in;
  BEN_TRACE_LINE(261);
  r.name = r.name.trim();
  BEN_TRACE_LINE(262);
  if (r.id.trim().empty()) {
    r.id = core_util__slugify(r.name);
  } else {
    r.id = core_util__slugify(r.id);
  }
  BEN_TRACE_LINE(266);
  if (((r.kind == ben::String("hearth_google")) && (!r.hearth_account_id.trim().empty()))) {
    auto p = string__strip_prefix(r.rclone_path.trim(), ben::String("/"));
    r.hearth_account_id = r.hearth_account_id.trim();
    r.hearth_email = r.hearth_email.trim();
    if (p.empty()) {
      r.uri = ben::String("rclone:hearth-gdrive:");
    } else {
      r.uri = (ben::String("rclone:hearth-gdrive:") + ben::to_str(p));
    }
    r.rclone_path = ben::move(p);
  } else {
    if (((r.kind == ben::String("rclone")) && (!r.rclone_remote.trim().empty()))) {
      auto rem = r.rclone_remote.trim();
      while (ben::str_ends_with(rem, ben::String(":"))) {
        rem = ben::ben_slice(rem, static_cast<int64_t>(0LL), (__ben_field_or_len(rem) - static_cast<int64_t>(1LL)));
      }
      auto p = r.rclone_path.trim();
      while (ben::str_starts_with(p, ben::String("/"))) {
        p = ben::ben_slice(p, static_cast<int64_t>(1LL), static_cast<int64_t>(p.size()));
      }
      if (p.empty()) {
        r.uri = (ben::String("rclone:") + ben::to_str(rem) + ben::String(":"));
      } else {
        r.uri = (ben::String("rclone:") + ben::to_str(rem) + ben::String(":") + ben::to_str(p));
      }
      r.rclone_remote = ben::move(rem);
      r.rclone_path = ben::move(p);
    } else {
      r.uri = r.uri.trim();
    }
  }
  BEN_TRACE_LINE(290);
  if (r.created_at.empty()) {
    r.created_at = core_util__fmt_iso_now();
  }
  BEN_TRACE_LINE(292);
  return r;
}

Plan core_config__normalize_plan(const Plan& p_in) {
  BEN_TRACE_FN("core_config__normalize_plan", "src/core_config.ben", 294);
  BEN_TRACE_LINE(295);
  auto p = p_in;
  BEN_TRACE_LINE(296);
  p.name = p.name.trim();
  BEN_TRACE_LINE(297);
  if (p.id.trim().empty()) {
    p.id = core_util__slugify(p.name);
  } else {
    p.id = core_util__slugify(p.id);
  }
  BEN_TRACE_LINE(301);
  ben::Array<ben::String> clean_paths;
  BEN_TRACE_LINE(302);
  { auto __ben_iter = p.paths;
  for (const auto& x : __ben_iter) {
    auto t = x.trim();
    if ((!t.empty())) {
      clean_paths.push_back(t);
    }
  } }
  BEN_TRACE_LINE(306);
  p.paths = ben::move(clean_paths);
  BEN_TRACE_LINE(307);
  ben::Array<ben::String> clean_ex;
  BEN_TRACE_LINE(308);
  { auto __ben_iter = p.excludes;
  for (const auto& x : __ben_iter) {
    auto t = x.trim();
    if ((!t.empty())) {
      clean_ex.push_back(t);
    }
  } }
  BEN_TRACE_LINE(312);
  p.excludes = ben::move(clean_ex);
  BEN_TRACE_LINE(313);
  if (p.created_at.empty()) {
    p.created_at = core_util__fmt_iso_now();
  }
  BEN_TRACE_LINE(315);
  return p;
}

BtrfsPlan core_config__normalize_btrfs_plan(const BtrfsPlan& b_in) {
  BEN_TRACE_FN("core_config__normalize_btrfs_plan", "src/core_config.ben", 317);
  BEN_TRACE_LINE(318);
  auto b = b_in;
  BEN_TRACE_LINE(319);
  b.name = b.name.trim();
  BEN_TRACE_LINE(320);
  if (b.id.trim().empty()) {
    b.id = core_util__slugify(b.name);
  } else {
    b.id = core_util__slugify(b.id);
  }
  BEN_TRACE_LINE(324);
  b.source_subvolume = b.source_subvolume.trim();
  BEN_TRACE_LINE(325);
  b.snapshot_dir = b.snapshot_dir.trim();
  BEN_TRACE_LINE(326);
  if (b.created_at.empty()) {
    b.created_at = core_util__fmt_iso_now();
  }
  BEN_TRACE_LINE(328);
  return b;
}

MaintenanceSchedule core_config___parse_maint(const ben::String& raw) {
  BEN_TRACE_FN("core_config___parse_maint", "src/core_config.ben", 330);
  BEN_TRACE_LINE(331);
  auto ms = MaintenanceSchedule{{}, {}, {}};
  BEN_TRACE_LINE(332);
  if (raw.trim().empty()) {
    return ms;
  }
  BEN_TRACE_LINE(334);
  auto es = core_util__json_object_entries(raw);
  BEN_TRACE_LINE(335);
  if (core_util__entry_has(es, ben::String("enabled"))) {
    ms.enabled = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("enabled")), false);
  }
  BEN_TRACE_LINE(337);
  if (core_util__entry_has(es, ben::String("calendar"))) {
    ms.calendar = core_util__val_as_str(core_util__entry_lookup(es, ben::String("calendar")), ms.calendar);
  }
  BEN_TRACE_LINE(339);
  if (core_util__entry_has(es, ben::String("max_unused"))) {
    ms.max_unused = core_util__val_as_str(core_util__entry_lookup(es, ben::String("max_unused")), ms.max_unused);
  }
  BEN_TRACE_LINE(341);
  return ms;
}

CheckSchedule core_config___parse_check(const ben::String& raw) {
  BEN_TRACE_FN("core_config___parse_check", "src/core_config.ben", 343);
  BEN_TRACE_LINE(344);
  auto cs = CheckSchedule{{}, {}, {}};
  BEN_TRACE_LINE(345);
  if (raw.trim().empty()) {
    return cs;
  }
  BEN_TRACE_LINE(347);
  auto es = core_util__json_object_entries(raw);
  BEN_TRACE_LINE(348);
  if (core_util__entry_has(es, ben::String("enabled"))) {
    cs.enabled = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("enabled")), false);
  }
  BEN_TRACE_LINE(350);
  if (core_util__entry_has(es, ben::String("calendar"))) {
    cs.calendar = core_util__val_as_str(core_util__entry_lookup(es, ben::String("calendar")), cs.calendar);
  }
  BEN_TRACE_LINE(352);
  if (core_util__entry_has(es, ben::String("read_data_subset"))) {
    cs.read_data_subset = core_util__val_as_str(core_util__entry_lookup(es, ben::String("read_data_subset")), cs.read_data_subset);
  }
  BEN_TRACE_LINE(354);
  return cs;
}

Schedule core_config___parse_schedule(const ben::String& raw, const ben::String& def_preset) {
  BEN_TRACE_FN("core_config___parse_schedule", "src/core_config.ben", 356);
  BEN_TRACE_LINE(357);
  auto sc = Schedule{{}, def_preset, {}, {}, {}, {}, {}, {}, {}};
  BEN_TRACE_LINE(358);
  if (raw.trim().empty()) {
    return sc;
  }
  BEN_TRACE_LINE(360);
  auto es = core_util__json_object_entries(raw);
  BEN_TRACE_LINE(361);
  if (core_util__entry_has(es, ben::String("enabled"))) {
    sc.enabled = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("enabled")), true);
  }
  BEN_TRACE_LINE(363);
  if (core_util__entry_has(es, ben::String("preset"))) {
    sc.preset = core_util__val_as_str(core_util__entry_lookup(es, ben::String("preset")), def_preset);
  }
  BEN_TRACE_LINE(365);
  if (core_util__entry_has(es, ben::String("time"))) {
    sc.time = core_util__val_as_str(core_util__entry_lookup(es, ben::String("time")), sc.time);
  }
  BEN_TRACE_LINE(367);
  if (core_util__entry_has(es, ben::String("weekday"))) {
    sc.weekday = core_util__val_as_str(core_util__entry_lookup(es, ben::String("weekday")), sc.weekday);
  }
  BEN_TRACE_LINE(369);
  if (core_util__entry_has(es, ben::String("day_of_month"))) {
    sc.day_of_month = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("day_of_month")), static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(371);
  if (core_util__entry_has(es, ben::String("interval_hours"))) {
    sc.interval_hours = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("interval_hours")), static_cast<int64_t>(6LL));
  }
  BEN_TRACE_LINE(373);
  if (core_util__entry_has(es, ben::String("on_calendar"))) {
    sc.on_calendar = core_util__val_as_str(core_util__entry_lookup(es, ben::String("on_calendar")), ben::String(""));
  }
  BEN_TRACE_LINE(375);
  if (core_util__entry_has(es, ben::String("persistent"))) {
    sc.persistent = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("persistent")), true);
  }
  BEN_TRACE_LINE(377);
  if (core_util__entry_has(es, ben::String("randomized_delay_sec"))) {
    sc.randomized_delay_sec = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("randomized_delay_sec")), static_cast<int64_t>(300LL));
  }
  BEN_TRACE_LINE(379);
  return sc;
}

Retention core_config___parse_retention(const ben::String& raw) {
  BEN_TRACE_FN("core_config___parse_retention", "src/core_config.ben", 381);
  BEN_TRACE_LINE(382);
  auto r = Retention{{}, {}, {}, {}, {}, {}, {}, {}};
  BEN_TRACE_LINE(383);
  if (raw.trim().empty()) {
    return r;
  }
  BEN_TRACE_LINE(385);
  auto es = core_util__json_object_entries(raw);
  BEN_TRACE_LINE(386);
  if (core_util__entry_has(es, ben::String("keep_last"))) {
    r.keep_last = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_last")), static_cast<int64_t>(5LL));
  }
  BEN_TRACE_LINE(388);
  if (core_util__entry_has(es, ben::String("keep_hourly"))) {
    r.keep_hourly = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_hourly")), static_cast<int64_t>(24LL));
  }
  BEN_TRACE_LINE(390);
  if (core_util__entry_has(es, ben::String("keep_daily"))) {
    r.keep_daily = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_daily")), static_cast<int64_t>(14LL));
  }
  BEN_TRACE_LINE(392);
  if (core_util__entry_has(es, ben::String("keep_weekly"))) {
    r.keep_weekly = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_weekly")), static_cast<int64_t>(8LL));
  }
  BEN_TRACE_LINE(394);
  if (core_util__entry_has(es, ben::String("keep_monthly"))) {
    r.keep_monthly = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_monthly")), static_cast<int64_t>(12LL));
  }
  BEN_TRACE_LINE(396);
  if (core_util__entry_has(es, ben::String("keep_yearly"))) {
    r.keep_yearly = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_yearly")), static_cast<int64_t>(3LL));
  }
  BEN_TRACE_LINE(398);
  if (core_util__entry_has(es, ben::String("keep_within"))) {
    r.keep_within = core_util__val_as_str(core_util__entry_lookup(es, ben::String("keep_within")), ben::String(""));
  }
  BEN_TRACE_LINE(400);
  if (core_util__entry_has(es, ben::String("prune_after_forget"))) {
    r.prune_after_forget = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("prune_after_forget")), false);
  }
  BEN_TRACE_LINE(402);
  return r;
}

Repo core_config___parse_repo(const ben::String& raw) {
  BEN_TRACE_FN("core_config___parse_repo", "src/core_config.ben", 404);
  BEN_TRACE_LINE(405);
  auto es = core_util__json_object_entries(raw);
  BEN_TRACE_LINE(406);
  auto r = Repo{{}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}};
  BEN_TRACE_LINE(407);
  r.id = core_util__val_as_str(core_util__entry_lookup(es, ben::String("id")), ben::String(""));
  BEN_TRACE_LINE(408);
  r.name = core_util__val_as_str(core_util__entry_lookup(es, ben::String("name")), ben::String(""));
  BEN_TRACE_LINE(409);
  r.kind = core_util__val_as_str(core_util__entry_lookup(es, ben::String("kind")), ben::String(""));
  BEN_TRACE_LINE(410);
  r.hearth_account_id = core_util__val_as_str(core_util__entry_lookup(es, ben::String("hearth_account_id")), ben::String(""));
  BEN_TRACE_LINE(411);
  r.hearth_email = core_util__val_as_str(core_util__entry_lookup(es, ben::String("hearth_email")), ben::String(""));
  BEN_TRACE_LINE(412);
  r.rclone_remote = core_util__val_as_str(core_util__entry_lookup(es, ben::String("rclone_remote")), ben::String(""));
  BEN_TRACE_LINE(413);
  r.rclone_path = core_util__val_as_str(core_util__entry_lookup(es, ben::String("rclone_path")), ben::String("Backups/cairn"));
  BEN_TRACE_LINE(414);
  r.uri = core_util__val_as_str(core_util__entry_lookup(es, ben::String("uri")), ben::String(""));
  BEN_TRACE_LINE(415);
  r.password_source = core_util__val_as_str(core_util__entry_lookup(es, ben::String("password_source")), ben::String("keyring"));
  BEN_TRACE_LINE(416);
  r.password_file = core_util__val_as_str(core_util__entry_lookup(es, ben::String("password_file")), ben::String(""));
  BEN_TRACE_LINE(417);
  if (core_util__entry_has(es, ben::String("flags"))) {
    r.flags = core_util__json_array_strings(core_util__entry_lookup(es, ben::String("flags")));
  }
  BEN_TRACE_LINE(419);
  if (core_util__entry_has(es, ben::String("auto_unlock"))) {
    r.auto_unlock = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("auto_unlock")), true);
  }
  BEN_TRACE_LINE(421);
  r.prune_policy = core_config___parse_maint(core_util__entry_lookup(es, ben::String("prune_policy")));
  BEN_TRACE_LINE(422);
  r.check_policy = core_config___parse_check(core_util__entry_lookup(es, ben::String("check_policy")));
  BEN_TRACE_LINE(423);
  r.created_at = core_util__val_as_str(core_util__entry_lookup(es, ben::String("created_at")), ben::String(""));
  BEN_TRACE_LINE(424);
  if (r.kind.empty()) {
    if (ben::str_starts_with(r.uri, ben::String("b2:"))) {
      r.kind = ben::String("b2");
    } else {
      if (ben::str_starts_with(r.uri, ben::String("s3:"))) {
        r.kind = ben::String("s3");
      } else {
        if (ben::str_starts_with(r.uri, ben::String("sftp:"))) {
          r.kind = ben::String("sftp");
        } else {
          if (ben::str_starts_with(r.uri, ben::String("rest:"))) {
            r.kind = ben::String("rest");
          } else {
            if ((ben::str_starts_with(r.uri, ben::String("/")) || ben::str_starts_with(r.uri, ben::String(".")))) {
              r.kind = ben::String("local");
            } else {
              if (ben::str_starts_with(r.uri, ben::String("rclone:"))) {
                r.kind = ben::String("rclone");
              } else {
                r.kind = ben::String("rclone");
              }
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(439);
  return core_config__normalize_repo(r);
}

Plan core_config___parse_plan(const ben::String& raw) {
  BEN_TRACE_FN("core_config___parse_plan", "src/core_config.ben", 441);
  BEN_TRACE_LINE(442);
  auto es = core_util__json_object_entries(raw);
  BEN_TRACE_LINE(443);
  auto p = Plan{{}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}};
  BEN_TRACE_LINE(444);
  p.id = core_util__val_as_str(core_util__entry_lookup(es, ben::String("id")), ben::String(""));
  BEN_TRACE_LINE(445);
  p.name = core_util__val_as_str(core_util__entry_lookup(es, ben::String("name")), ben::String(""));
  BEN_TRACE_LINE(446);
  p.repo_id = core_util__val_as_str(core_util__entry_lookup(es, ben::String("repo_id")), ben::String(""));
  BEN_TRACE_LINE(447);
  if (core_util__entry_has(es, ben::String("paths"))) {
    p.paths = core_util__json_array_strings(core_util__entry_lookup(es, ben::String("paths")));
  }
  BEN_TRACE_LINE(449);
  if (core_util__entry_has(es, ben::String("excludes"))) {
    p.excludes = core_util__json_array_strings(core_util__entry_lookup(es, ben::String("excludes")));
  }
  BEN_TRACE_LINE(451);
  if (core_util__entry_has(es, ben::String("exclude_caches"))) {
    p.exclude_caches = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("exclude_caches")), true);
  }
  BEN_TRACE_LINE(453);
  if (core_util__entry_has(es, ben::String("one_file_system"))) {
    p.one_file_system = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("one_file_system")), false);
  }
  BEN_TRACE_LINE(455);
  if (core_util__entry_has(es, ben::String("tags"))) {
    p.tags = core_util__json_array_strings(core_util__entry_lookup(es, ben::String("tags")));
  }
  BEN_TRACE_LINE(457);
  p.schedule = core_config___parse_schedule(core_util__entry_lookup(es, ben::String("schedule")), ben::String("daily"));
  BEN_TRACE_LINE(458);
  p.retention = core_config___parse_retention(core_util__entry_lookup(es, ben::String("retention")));
  BEN_TRACE_LINE(459);
  if (core_util__entry_has(es, ben::String("hooks"))) {
    ben::Array<Hook> hs;
    { auto __ben_iter = core_util__json_array_items(core_util__entry_lookup(es, ben::String("hooks")));
    for (const auto& hraw : __ben_iter) {
      auto hes = core_util__json_object_entries(hraw);
      hs.push_back(Hook{core_util__val_as_str(core_util__entry_lookup(hes, ben::String("phase")), ben::String("pre_backup")), core_util__val_as_str(core_util__entry_lookup(hes, ben::String("command")), ben::String("")), core_util__val_as_str(core_util__entry_lookup(hes, ben::String("on_error")), ben::String("fail"))});
    } }
    p.hooks = ben::move(hs);
  }
  BEN_TRACE_LINE(469);
  p.created_at = core_util__val_as_str(core_util__entry_lookup(es, ben::String("created_at")), ben::String(""));
  BEN_TRACE_LINE(470);
  return core_config__normalize_plan(p);
}

BtrfsPlan core_config___parse_btrfs(const ben::String& raw) {
  BEN_TRACE_FN("core_config___parse_btrfs", "src/core_config.ben", 472);
  BEN_TRACE_LINE(473);
  auto es = core_util__json_object_entries(raw);
  BEN_TRACE_LINE(474);
  auto b = BtrfsPlan{{}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}};
  BEN_TRACE_LINE(475);
  b.id = core_util__val_as_str(core_util__entry_lookup(es, ben::String("id")), ben::String(""));
  BEN_TRACE_LINE(476);
  b.name = core_util__val_as_str(core_util__entry_lookup(es, ben::String("name")), ben::String(""));
  BEN_TRACE_LINE(477);
  b.source_subvolume = core_util__val_as_str(core_util__entry_lookup(es, ben::String("source_subvolume")), ben::String("/home"));
  BEN_TRACE_LINE(478);
  b.snapshot_dir = core_util__val_as_str(core_util__entry_lookup(es, ben::String("snapshot_dir")), ben::String("/home/.snapshots"));
  BEN_TRACE_LINE(479);
  if (core_util__entry_has(es, ben::String("read_only"))) {
    b.read_only = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("read_only")), true);
  }
  BEN_TRACE_LINE(481);
  if (core_util__entry_has(es, ben::String("use_pkexec"))) {
    b.use_pkexec = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("use_pkexec")), false);
  }
  BEN_TRACE_LINE(483);
  b.schedule = core_config___parse_schedule(core_util__entry_lookup(es, ben::String("schedule")), ben::String("hourly"));
  BEN_TRACE_LINE(484);
  if (core_util__entry_has(es, ben::String("keep_last"))) {
    b.keep_last = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_last")), static_cast<int64_t>(5LL));
  }
  BEN_TRACE_LINE(486);
  if (core_util__entry_has(es, ben::String("keep_hourly"))) {
    b.keep_hourly = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_hourly")), static_cast<int64_t>(24LL));
  }
  BEN_TRACE_LINE(488);
  if (core_util__entry_has(es, ben::String("keep_daily"))) {
    b.keep_daily = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_daily")), static_cast<int64_t>(7LL));
  }
  BEN_TRACE_LINE(490);
  if (core_util__entry_has(es, ben::String("keep_weekly"))) {
    b.keep_weekly = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_weekly")), static_cast<int64_t>(4LL));
  }
  BEN_TRACE_LINE(492);
  if (core_util__entry_has(es, ben::String("keep_monthly"))) {
    b.keep_monthly = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("keep_monthly")), static_cast<int64_t>(6LL));
  }
  BEN_TRACE_LINE(494);
  b.created_at = core_util__val_as_str(core_util__entry_lookup(es, ben::String("created_at")), ben::String(""));
  BEN_TRACE_LINE(495);
  return core_config__normalize_btrfs_plan(b);
}

Settings core_config___parse_settings(const ben::String& raw) {
  BEN_TRACE_FN("core_config___parse_settings", "src/core_config.ben", 497);
  BEN_TRACE_LINE(498);
  auto st = Settings{{}, {}, {}, {}, {}, {}};
  BEN_TRACE_LINE(499);
  if (raw.trim().empty()) {
    return st;
  }
  BEN_TRACE_LINE(501);
  auto es = core_util__json_object_entries(raw);
  BEN_TRACE_LINE(502);
  st.appearance = core_util__val_as_str(core_util__entry_lookup(es, ben::String("appearance")), ben::String("auto"));
  BEN_TRACE_LINE(503);
  st.restic_binary = core_util__val_as_str(core_util__entry_lookup(es, ben::String("restic_binary")), ben::String(""));
  BEN_TRACE_LINE(504);
  st.rclone_binary = core_util__val_as_str(core_util__entry_lookup(es, ben::String("rclone_binary")), ben::String(""));
  BEN_TRACE_LINE(505);
  if (core_util__entry_has(es, ben::String("notify_success"))) {
    st.notify_success = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("notify_success")), false);
  }
  BEN_TRACE_LINE(507);
  if (core_util__entry_has(es, ben::String("notify_error"))) {
    st.notify_error = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("notify_error")), true);
  }
  BEN_TRACE_LINE(509);
  if (core_util__entry_has(es, ben::String("systemd_auto_sync"))) {
    st.systemd_auto_sync = core_util__val_as_bool(core_util__entry_lookup(es, ben::String("systemd_auto_sync")), true);
  }
  BEN_TRACE_LINE(511);
  return st;
}

ben::String core_config___encode_schedule(const Schedule& s) {
  BEN_TRACE_FN("core_config___encode_schedule", "src/core_config.ben", 513);
  BEN_TRACE_LINE(514);
  return json__obj(ben::make_arr_or_tup(json__kv_bool(ben::String("enabled"), s.enabled), json__kv(ben::String("preset"), s.preset), json__kv(ben::String("time"), s.time), json__kv(ben::String("weekday"), s.weekday), json__kv_int(ben::String("day_of_month"), s.day_of_month), json__kv_int(ben::String("interval_hours"), s.interval_hours), json__kv(ben::String("on_calendar"), s.on_calendar), json__kv_bool(ben::String("persistent"), s.persistent), json__kv_int(ben::String("randomized_delay_sec"), s.randomized_delay_sec)));
}

ben::String core_config___encode_retention(const Retention& r) {
  BEN_TRACE_FN("core_config___encode_retention", "src/core_config.ben", 526);
  BEN_TRACE_LINE(527);
  return json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("keep_last"), r.keep_last), json__kv_int(ben::String("keep_hourly"), r.keep_hourly), json__kv_int(ben::String("keep_daily"), r.keep_daily), json__kv_int(ben::String("keep_weekly"), r.keep_weekly), json__kv_int(ben::String("keep_monthly"), r.keep_monthly), json__kv_int(ben::String("keep_yearly"), r.keep_yearly), json__kv(ben::String("keep_within"), r.keep_within), json__kv_bool(ben::String("prune_after_forget"), r.prune_after_forget)));
}

ben::String core_config___encode_repo(const Repo& r) {
  BEN_TRACE_FN("core_config___encode_repo", "src/core_config.ben", 538);
  BEN_TRACE_LINE(539);
  auto prune_j = json__obj(ben::make_arr_or_tup(json__kv_bool(ben::String("enabled"), r.prune_policy.enabled), json__kv(ben::String("calendar"), r.prune_policy.calendar), json__kv(ben::String("max_unused"), r.prune_policy.max_unused)));
  BEN_TRACE_LINE(544);
  auto check_j = json__obj(ben::make_arr_or_tup(json__kv_bool(ben::String("enabled"), r.check_policy.enabled), json__kv(ben::String("calendar"), r.check_policy.calendar), json__kv(ben::String("read_data_subset"), r.check_policy.read_data_subset)));
  BEN_TRACE_LINE(549);
  return json__obj(ben::make_arr_or_tup(json__kv(ben::String("id"), r.id), json__kv(ben::String("name"), r.name), json__kv(ben::String("kind"), r.kind), json__kv(ben::String("hearth_account_id"), r.hearth_account_id), json__kv(ben::String("hearth_email"), r.hearth_email), json__kv(ben::String("rclone_remote"), r.rclone_remote), json__kv(ben::String("rclone_path"), r.rclone_path), json__kv(ben::String("uri"), r.uri), json__kv(ben::String("password_source"), r.password_source), json__kv(ben::String("password_file"), r.password_file), (ben::to_str(json__quote(ben::String("flags"))) + ben::String(":") + ben::to_str(core_util__json_str_arr(r.flags))), json__kv_bool(ben::String("auto_unlock"), r.auto_unlock), (ben::to_str(json__quote(ben::String("prune_policy"))) + ben::String(":") + ben::to_str(prune_j)), (ben::to_str(json__quote(ben::String("check_policy"))) + ben::String(":") + ben::to_str(check_j)), json__kv(ben::String("created_at"), r.created_at)));
}

ben::String core_config___encode_plan(const Plan& p) {
  BEN_TRACE_FN("core_config___encode_plan", "src/core_config.ben", 567);
  BEN_TRACE_LINE(568);
  ben::Array<ben::String> hooks_j;
  BEN_TRACE_LINE(569);
  { auto __ben_iter = p.hooks;
  for (const auto& h : __ben_iter) {
    hooks_j.push_back(json__obj(ben::make_arr_or_tup(json__kv(ben::String("phase"), h.phase), json__kv(ben::String("command"), h.command), json__kv(ben::String("on_error"), h.on_error))));
  } }
  BEN_TRACE_LINE(575);
  return json__obj(ben::make_arr_or_tup(json__kv(ben::String("id"), p.id), json__kv(ben::String("name"), p.name), json__kv(ben::String("repo_id"), p.repo_id), (ben::to_str(json__quote(ben::String("paths"))) + ben::String(":") + ben::to_str(core_util__json_str_arr(p.paths))), (ben::to_str(json__quote(ben::String("excludes"))) + ben::String(":") + ben::to_str(core_util__json_str_arr(p.excludes))), json__kv_bool(ben::String("exclude_caches"), p.exclude_caches), json__kv_bool(ben::String("one_file_system"), p.one_file_system), (ben::to_str(json__quote(ben::String("tags"))) + ben::String(":") + ben::to_str(core_util__json_str_arr(p.tags))), (ben::to_str(json__quote(ben::String("schedule"))) + ben::String(":") + ben::to_str(core_config___encode_schedule(p.schedule))), (ben::to_str(json__quote(ben::String("retention"))) + ben::String(":") + ben::to_str(core_config___encode_retention(p.retention))), (ben::to_str(json__quote(ben::String("hooks"))) + ben::String(":") + ben::to_str(json__arr(hooks_j))), json__kv(ben::String("created_at"), p.created_at)));
}

ben::String core_config___encode_btrfs(const BtrfsPlan& b) {
  BEN_TRACE_FN("core_config___encode_btrfs", "src/core_config.ben", 590);
  BEN_TRACE_LINE(591);
  return json__obj(ben::make_arr_or_tup(json__kv(ben::String("id"), b.id), json__kv(ben::String("name"), b.name), json__kv(ben::String("source_subvolume"), b.source_subvolume), json__kv(ben::String("snapshot_dir"), b.snapshot_dir), json__kv_bool(ben::String("read_only"), b.read_only), json__kv_bool(ben::String("use_pkexec"), b.use_pkexec), (ben::to_str(json__quote(ben::String("schedule"))) + ben::String(":") + ben::to_str(core_config___encode_schedule(b.schedule))), json__kv_int(ben::String("keep_last"), b.keep_last), json__kv_int(ben::String("keep_hourly"), b.keep_hourly), json__kv_int(ben::String("keep_daily"), b.keep_daily), json__kv_int(ben::String("keep_weekly"), b.keep_weekly), json__kv_int(ben::String("keep_monthly"), b.keep_monthly), json__kv(ben::String("created_at"), b.created_at)));
}

ben::String core_config__encode_config(const CairnConfig& cfg) {
  BEN_TRACE_FN("core_config__encode_config", "src/core_config.ben", 607);
  BEN_TRACE_LINE(608);
  ben::Array<ben::String> rs;
  BEN_TRACE_LINE(609);
  { auto __ben_iter = cfg.repos;
  for (const auto& r : __ben_iter) {
    rs.push_back(core_config___encode_repo(r));
  } }
  BEN_TRACE_LINE(611);
  ben::Array<ben::String> ps;
  BEN_TRACE_LINE(612);
  { auto __ben_iter = cfg.plans;
  for (const auto& p : __ben_iter) {
    ps.push_back(core_config___encode_plan(p));
  } }
  BEN_TRACE_LINE(614);
  ben::Array<ben::String> bs;
  BEN_TRACE_LINE(615);
  { auto __ben_iter = cfg.btrfs_plans;
  for (const auto& b : __ben_iter) {
    bs.push_back(core_config___encode_btrfs(b));
  } }
  BEN_TRACE_LINE(617);
  auto st_j = json__obj(ben::make_arr_or_tup(json__kv(ben::String("appearance"), cfg.settings.appearance), json__kv(ben::String("restic_binary"), cfg.settings.restic_binary), json__kv(ben::String("rclone_binary"), cfg.settings.rclone_binary), json__kv_bool(ben::String("notify_success"), cfg.settings.notify_success), json__kv_bool(ben::String("notify_error"), cfg.settings.notify_error), json__kv_bool(ben::String("systemd_auto_sync"), cfg.settings.systemd_auto_sync)));
  BEN_TRACE_LINE(625);
  return json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("version"), cfg.version), (ben::to_str(json__quote(ben::String("repos"))) + ben::String(":") + ben::to_str(json__arr(rs))), (ben::to_str(json__quote(ben::String("plans"))) + ben::String(":") + ben::to_str(json__arr(ps))), (ben::to_str(json__quote(ben::String("btrfs_plans"))) + ben::String(":") + ben::to_str(json__arr(bs))), (ben::to_str(json__quote(ben::String("settings"))) + ben::String(":") + ben::to_str(st_j))));
}

CairnConfig core_config__load_config() {
  BEN_TRACE_FN("core_config__load_config", "src/core_config.ben", 633);
  BEN_TRACE_LINE(634);
  auto p = core_paths__cairn_config_path();
  BEN_TRACE_LINE(635);
  if ((!fs__path_exists(p))) {
    return CairnConfig{{}, {}, {}, {}, {}};
  }
  BEN_TRACE_LINE(637);
  auto raw = ben::or_else(fs__read_text(p), ben::String(""));
  BEN_TRACE_LINE(638);
  if (raw.trim().empty()) {
    return CairnConfig{{}, {}, {}, {}, {}};
  }
  BEN_TRACE_LINE(640);
  auto es = core_util__json_object_entries(raw);
  BEN_TRACE_LINE(641);
  auto cfg = CairnConfig{{}, {}, {}, {}, {}};
  BEN_TRACE_LINE(642);
  if (core_util__entry_has(es, ben::String("version"))) {
    cfg.version = core_util__val_as_i64(core_util__entry_lookup(es, ben::String("version")), static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(644);
  ben::Array<Repo> repos;
  BEN_TRACE_LINE(645);
  { auto __ben_iter = core_util__json_array_items(core_util__entry_lookup(es, ben::String("repos")));
  for (const auto& item : __ben_iter) {
    auto r = core_config___parse_repo(item);
    if (((!r.name.empty()) || (!r.id.empty()))) {
      repos.push_back(r);
    }
  } }
  BEN_TRACE_LINE(649);
  cfg.repos = repos;
  BEN_TRACE_LINE(650);
  ben::Array<Plan> plans;
  BEN_TRACE_LINE(651);
  { auto __ben_iter = core_util__json_array_items(core_util__entry_lookup(es, ben::String("plans")));
  for (const auto& item : __ben_iter) {
    auto pl = core_config___parse_plan(item);
    if (((!pl.name.empty()) || (!pl.id.empty()))) {
      if ((pl.repo_id.empty() && (!repos.empty()))) {
        auto pl2 = pl;
        pl2.repo_id = ben::get_idx<0>(repos).id;
        plans.push_back(pl2);
      } else {
        plans.push_back(pl);
      }
    }
  } }
  BEN_TRACE_LINE(660);
  cfg.plans = ben::move(plans);
  BEN_TRACE_LINE(661);
  ben::Array<BtrfsPlan> bplans;
  BEN_TRACE_LINE(662);
  { auto __ben_iter = core_util__json_array_items(core_util__entry_lookup(es, ben::String("btrfs_plans")));
  for (const auto& item : __ben_iter) {
    auto bp = core_config___parse_btrfs(item);
    if (((!bp.name.empty()) || (!bp.id.empty()))) {
      bplans.push_back(bp);
    }
  } }
  BEN_TRACE_LINE(666);
  cfg.btrfs_plans = ben::move(bplans);
  BEN_TRACE_LINE(667);
  cfg.settings = core_config___parse_settings(core_util__entry_lookup(es, ben::String("settings")));
  BEN_TRACE_LINE(668);
  return cfg;
}

bool core_config__save(const CairnConfig& cfg) {
  BEN_TRACE_FN("core_config__save", "src/core_config.ben", 670);
  BEN_TRACE_LINE(671);
  auto p = core_paths__cairn_config_path();
  BEN_TRACE_LINE(672);
  core_paths__ensure_parent(p);
  BEN_TRACE_LINE(673);
  auto tmp = (ben::to_str(p) + ben::String(".tmp"));
  BEN_TRACE_LINE(674);
  auto body = (ben::to_str(core_config__encode_config(cfg)) + ben::String("\n"));
  BEN_TRACE_LINE(675);
  auto w = fs__write_text(tmp, body);
  BEN_TRACE_LINE(676);
  if ((!static_cast<bool>(w))) {
    return false;
  }
  BEN_TRACE_LINE(678);
  auto mv = fs__move_path(tmp, p);
  BEN_TRACE_LINE(679);
  if ((!static_cast<bool>(mv))) {
    return false;
  }
  BEN_TRACE_LINE(681);
  return true;
}

ben::Option<Repo> core_config__find_repo(const CairnConfig& cfg, const ben::String& id) {
  BEN_TRACE_FN("core_config__find_repo", "src/core_config.ben", 683);
  BEN_TRACE_LINE(684);
  { auto __ben_iter = cfg.repos;
  for (const auto& r : __ben_iter) {
    if ((r.id == id)) {
      return ben::some(r);
    }
  } }
  BEN_TRACE_LINE(687);
  return ben::None;
}

ben::Option<Plan> core_config__find_plan(const CairnConfig& cfg, const ben::String& id) {
  BEN_TRACE_FN("core_config__find_plan", "src/core_config.ben", 689);
  BEN_TRACE_LINE(690);
  { auto __ben_iter = cfg.plans;
  for (const auto& p : __ben_iter) {
    if ((p.id == id)) {
      return ben::some(p);
    }
  } }
  BEN_TRACE_LINE(693);
  return ben::None;
}

ben::Option<BtrfsPlan> core_config__find_btrfs_plan(const CairnConfig& cfg, const ben::String& id) {
  BEN_TRACE_FN("core_config__find_btrfs_plan", "src/core_config.ben", 695);
  BEN_TRACE_LINE(696);
  { auto __ben_iter = cfg.btrfs_plans;
  for (const auto& b : __ben_iter) {
    if ((b.id == id)) {
      return ben::some(b);
    }
  } }
  BEN_TRACE_LINE(699);
  return ben::None;
}

Repo core_config__upsert_repo(CairnConfig& cfg, const Repo& r_in) {
  BEN_TRACE_FN("core_config__upsert_repo", "src/core_config.ben", 701);
  BEN_TRACE_LINE(702);
  auto r = core_config__normalize_repo(r_in);
  BEN_TRACE_LINE(703);
  int64_t idx = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(704);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(705);
  while ((i < __ben_field_or_len(cfg.repos))) {
    if ((cfg.repos[i].id == r.id)) {
      idx = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(710);
  if ((idx >= static_cast<int64_t>(0LL))) {
    cfg.repos.set(idx, r);
  } else {
    cfg.repos.push_back(r);
  }
  BEN_TRACE_LINE(714);
  return r;
}

bool core_config__remove_repo(CairnConfig& cfg, const ben::String& id) {
  BEN_TRACE_FN("core_config__remove_repo", "src/core_config.ben", 716);
  BEN_TRACE_LINE(717);
  ben::Array<Repo> out;
  BEN_TRACE_LINE(718);
  auto found = false;
  BEN_TRACE_LINE(719);
  { auto __ben_iter = cfg.repos;
  for (const auto& r : __ben_iter) {
    if ((r.id == id)) {
      found = true;
    } else {
      out.push_back(r);
    }
  } }
  BEN_TRACE_LINE(724);
  if ((!found)) {
    return false;
  }
  BEN_TRACE_LINE(726);
  cfg.repos = ben::move(out);
  BEN_TRACE_LINE(727);
  ben::Array<Plan> pout;
  BEN_TRACE_LINE(728);
  { auto __ben_iter = cfg.plans;
  for (const auto& p : __ben_iter) {
    if ((p.repo_id != id)) {
      pout.push_back(p);
    }
  } }
  BEN_TRACE_LINE(731);
  cfg.plans = ben::move(pout);
  BEN_TRACE_LINE(732);
  return true;
}

Plan core_config__upsert_plan(CairnConfig& cfg, const Plan& p_in) {
  BEN_TRACE_FN("core_config__upsert_plan", "src/core_config.ben", 734);
  BEN_TRACE_LINE(735);
  auto p = core_config__normalize_plan(p_in);
  BEN_TRACE_LINE(736);
  int64_t idx = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(737);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(738);
  while ((i < __ben_field_or_len(cfg.plans))) {
    if ((cfg.plans[i].id == p.id)) {
      idx = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(743);
  if ((idx >= static_cast<int64_t>(0LL))) {
    cfg.plans.set(idx, p);
  } else {
    cfg.plans.push_back(p);
  }
  BEN_TRACE_LINE(747);
  return p;
}

bool core_config__remove_plan(CairnConfig& cfg, const ben::String& id) {
  BEN_TRACE_FN("core_config__remove_plan", "src/core_config.ben", 749);
  BEN_TRACE_LINE(750);
  ben::Array<Plan> out;
  BEN_TRACE_LINE(751);
  auto found = false;
  BEN_TRACE_LINE(752);
  { auto __ben_iter = cfg.plans;
  for (const auto& p : __ben_iter) {
    if ((p.id == id)) {
      found = true;
    } else {
      out.push_back(p);
    }
  } }
  BEN_TRACE_LINE(757);
  if ((!found)) {
    return false;
  }
  BEN_TRACE_LINE(759);
  cfg.plans = ben::move(out);
  BEN_TRACE_LINE(760);
  return true;
}

BtrfsPlan core_config__upsert_btrfs_plan(CairnConfig& cfg, const BtrfsPlan& b_in) {
  BEN_TRACE_FN("core_config__upsert_btrfs_plan", "src/core_config.ben", 762);
  BEN_TRACE_LINE(763);
  auto b = core_config__normalize_btrfs_plan(b_in);
  BEN_TRACE_LINE(764);
  int64_t idx = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(765);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(766);
  while ((i < __ben_field_or_len(cfg.btrfs_plans))) {
    if ((cfg.btrfs_plans[i].id == b.id)) {
      idx = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(771);
  if ((idx >= static_cast<int64_t>(0LL))) {
    cfg.btrfs_plans.set(idx, b);
  } else {
    cfg.btrfs_plans.push_back(b);
  }
  BEN_TRACE_LINE(775);
  return b;
}

bool core_config__remove_btrfs_plan(CairnConfig& cfg, const ben::String& id) {
  BEN_TRACE_FN("core_config__remove_btrfs_plan", "src/core_config.ben", 777);
  BEN_TRACE_LINE(778);
  ben::Array<BtrfsPlan> out;
  BEN_TRACE_LINE(779);
  auto found = false;
  BEN_TRACE_LINE(780);
  { auto __ben_iter = cfg.btrfs_plans;
  for (const auto& b : __ben_iter) {
    if ((b.id == id)) {
      found = true;
    } else {
      out.push_back(b);
    }
  } }
  BEN_TRACE_LINE(785);
  if ((!found)) {
    return false;
  }
  BEN_TRACE_LINE(787);
  cfg.btrfs_plans = ben::move(out);
  BEN_TRACE_LINE(788);
  return true;
}

CairnConfig core_config__cairn_load_config() {
  BEN_TRACE_FN("core_config__cairn_load_config", "src/core_config.ben", 790);
  BEN_TRACE_LINE(791);
  return core_config__load_config();
}

