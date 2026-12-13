#include "ben_common.hpp"

void bridge___open_new_repo(CairnController& ctl) {
  BEN_TRACE_FN("bridge___open_new_repo", "src/bridge.ben", 18);
  BEN_TRACE_LINE(19);
  ctl.repo_edit_id = ben::String("");
  BEN_TRACE_LINE(20);
  ctl.repo_name = ben::String("");
  BEN_TRACE_LINE(21);
  ctl.repo_kind = ben::String("rclone");
  BEN_TRACE_LINE(22);
  ctl.repo_rclone_remote = ben::String("");
  BEN_TRACE_LINE(23);
  if ((!ctl.rclone.remotes.empty())) {
    ctl.repo_rclone_remote = ben::get_idx<0>(ctl.rclone.remotes).name;
  }
  BEN_TRACE_LINE(25);
  ctl.repo_rclone_path = ben::String("Backups/cairn");
  BEN_TRACE_LINE(26);
  ctl.repo_uri = ben::String("");
  BEN_TRACE_LINE(27);
  ctl.repo_pw = core_secrets__generate_password();
  BEN_TRACE_LINE(28);
  ctl.repo_pw_file = ben::String("");
  BEN_TRACE_LINE(29);
  ctl.repo_auto_unlock = true;
  BEN_TRACE_LINE(30);
  ctl.repo_prune_on = false;
  BEN_TRACE_LINE(31);
  ctl.repo_check_on = false;
  BEN_TRACE_LINE(32);
  ctl.active_sheet = ben::String("repo");
  BEN_TRACE_LINE(33);
  ctl.focused_field = ben::String("repo_name");
}

void bridge___open_edit_repo(CairnController& ctl, const ben::String& rid) {
  BEN_TRACE_FN("bridge___open_edit_repo", "src/bridge.ben", 35);
  BEN_TRACE_LINE(36);
  auto ro = core_config__find_repo(ctl.cfg, rid);
  BEN_TRACE_LINE(37);
  if (ro.is_none()) {
    return;
  }
  BEN_TRACE_LINE(39);
  auto r = ro.unwrap();
  BEN_TRACE_LINE(40);
  ctl.repo_edit_id = r.id;
  BEN_TRACE_LINE(41);
  ctl.repo_name = r.name;
  BEN_TRACE_LINE(42);
  ctl.repo_kind = r.kind;
  BEN_TRACE_LINE(43);
  ctl.repo_rclone_remote = r.rclone_remote;
  BEN_TRACE_LINE(44);
  ctl.repo_rclone_path = r.rclone_path;
  BEN_TRACE_LINE(45);
  ctl.repo_uri = r.uri;
  BEN_TRACE_LINE(46);
  ctl.repo_pw = ben::String("");
  BEN_TRACE_LINE(47);
  ctl.repo_pw_file = r.password_file;
  BEN_TRACE_LINE(48);
  ctl.repo_auto_unlock = r.auto_unlock;
  BEN_TRACE_LINE(49);
  ctl.repo_prune_on = r.prune_policy.enabled;
  BEN_TRACE_LINE(50);
  ctl.repo_check_on = r.check_policy.enabled;
  BEN_TRACE_LINE(51);
  ctl.active_sheet = ben::String("repo");
  BEN_TRACE_LINE(52);
  ctl.focused_field = ben::String("repo_name");
}

void bridge___open_new_plan(CairnController& ctl, const ben::String& rid) {
  BEN_TRACE_FN("bridge___open_new_plan", "src/bridge.ben", 54);
  BEN_TRACE_LINE(55);
  ctl.plan_edit_id = ben::String("");
  BEN_TRACE_LINE(56);
  ctl.plan_name = ben::String("");
  BEN_TRACE_LINE(57);
  ctl.plan_repo_id = rid;
  BEN_TRACE_LINE(58);
  if ((ctl.plan_repo_id.empty() && (!ctl.cfg.repos.empty()))) {
    ctl.plan_repo_id = ben::get_idx<0>(ctl.cfg.repos).id;
  }
  BEN_TRACE_LINE(60);
  ctl.plan_paths_csv = ben::String("/home/ben/Documents");
  BEN_TRACE_LINE(61);
  ctl.plan_excludes_csv = ben::String("**/.cache/**,**/node_modules/**");
  BEN_TRACE_LINE(62);
  ctl.plan_sched_preset = ben::String("daily");
  BEN_TRACE_LINE(63);
  ctl.plan_sched_time = ben::String("02:00");
  BEN_TRACE_LINE(64);
  ctl.plan_keep_daily = static_cast<int64_t>(14LL);
  BEN_TRACE_LINE(65);
  ctl.plan_keep_weekly = static_cast<int64_t>(8LL);
  BEN_TRACE_LINE(66);
  ctl.plan_prune_after = false;
  BEN_TRACE_LINE(67);
  ctl.active_sheet = ben::String("plan");
  BEN_TRACE_LINE(68);
  ctl.focused_field = ben::String("plan_name");
}

void bridge___open_edit_plan(CairnController& ctl, const ben::String& pid) {
  BEN_TRACE_FN("bridge___open_edit_plan", "src/bridge.ben", 70);
  BEN_TRACE_LINE(71);
  auto po = core_config__find_plan(ctl.cfg, pid);
  BEN_TRACE_LINE(72);
  if (po.is_none()) {
    return;
  }
  BEN_TRACE_LINE(74);
  auto p = po.unwrap();
  BEN_TRACE_LINE(75);
  ctl.plan_edit_id = p.id;
  BEN_TRACE_LINE(76);
  ctl.plan_name = p.name;
  BEN_TRACE_LINE(77);
  ctl.plan_repo_id = p.repo_id;
  BEN_TRACE_LINE(78);
  ctl.plan_paths_csv = string__join(p.paths, ben::String(", "));
  BEN_TRACE_LINE(79);
  ctl.plan_excludes_csv = string__join(p.excludes, ben::String(", "));
  BEN_TRACE_LINE(80);
  ctl.plan_sched_preset = p.schedule.preset;
  BEN_TRACE_LINE(81);
  ctl.plan_sched_time = p.schedule.time;
  BEN_TRACE_LINE(82);
  ctl.plan_keep_daily = p.retention.keep_daily;
  BEN_TRACE_LINE(83);
  ctl.plan_keep_weekly = p.retention.keep_weekly;
  BEN_TRACE_LINE(84);
  ctl.plan_prune_after = p.retention.prune_after_forget;
  BEN_TRACE_LINE(85);
  ctl.active_sheet = ben::String("plan");
  BEN_TRACE_LINE(86);
  ctl.focused_field = ben::String("plan_name");
}

void bridge___open_new_btrfs(CairnController& ctl) {
  BEN_TRACE_FN("bridge___open_new_btrfs", "src/bridge.ben", 88);
  BEN_TRACE_LINE(89);
  ctl.btrfs_edit_id = ben::String("");
  BEN_TRACE_LINE(90);
  ctl.btrfs_name = ben::String("Home Snapshots");
  BEN_TRACE_LINE(91);
  ctl.btrfs_source = ben::String("/home");
  BEN_TRACE_LINE(92);
  ctl.btrfs_dest = ben::String("/home/.snapshots");
  BEN_TRACE_LINE(93);
  ctl.btrfs_sched = ben::String("hourly");
  BEN_TRACE_LINE(94);
  ctl.btrfs_ro = true;
  BEN_TRACE_LINE(95);
  ctl.btrfs_pkexec = false;
  BEN_TRACE_LINE(96);
  ctl.active_sheet = ben::String("btrfs");
  BEN_TRACE_LINE(97);
  ctl.focused_field = ben::String("btrfs_name");
}

void bridge___open_edit_btrfs(CairnController& ctl, const ben::String& bid) {
  BEN_TRACE_FN("bridge___open_edit_btrfs", "src/bridge.ben", 99);
  BEN_TRACE_LINE(100);
  auto bo = core_config__find_btrfs_plan(ctl.cfg, bid);
  BEN_TRACE_LINE(101);
  if (bo.is_none()) {
    return;
  }
  BEN_TRACE_LINE(103);
  auto b = bo.unwrap();
  BEN_TRACE_LINE(104);
  ctl.btrfs_edit_id = b.id;
  BEN_TRACE_LINE(105);
  ctl.btrfs_name = b.name;
  BEN_TRACE_LINE(106);
  ctl.btrfs_source = b.source_subvolume;
  BEN_TRACE_LINE(107);
  ctl.btrfs_dest = b.snapshot_dir;
  BEN_TRACE_LINE(108);
  ctl.btrfs_sched = b.schedule.preset;
  BEN_TRACE_LINE(109);
  ctl.btrfs_ro = b.read_only;
  BEN_TRACE_LINE(110);
  ctl.btrfs_pkexec = b.use_pkexec;
  BEN_TRACE_LINE(111);
  ctl.active_sheet = ben::String("btrfs");
  BEN_TRACE_LINE(112);
  ctl.focused_field = ben::String("btrfs_name");
}

void bridge___open_settings(CairnController& ctl) {
  BEN_TRACE_FN("bridge___open_settings", "src/bridge.ben", 114);
  BEN_TRACE_LINE(115);
  ctl.set_appearance = ctl.cfg.settings.appearance;
  BEN_TRACE_LINE(116);
  ctl.set_restic_bin = ctl.cfg.settings.restic_binary;
  BEN_TRACE_LINE(117);
  ctl.set_rclone_bin = ctl.cfg.settings.rclone_binary;
  BEN_TRACE_LINE(118);
  ctl.set_notify_ok = ctl.cfg.settings.notify_success;
  BEN_TRACE_LINE(119);
  ctl.set_notify_err = ctl.cfg.settings.notify_error;
  BEN_TRACE_LINE(120);
  ctl.set_auto_sync = ctl.cfg.settings.systemd_auto_sync;
  BEN_TRACE_LINE(121);
  ctl.active_sheet = ben::String("settings");
  BEN_TRACE_LINE(122);
  ctl.focused_field = ben::String("set_restic_bin");
}

void bridge___save_repo(CairnController& ctl) {
  BEN_TRACE_FN("bridge___save_repo", "src/bridge.ben", 124);
  BEN_TRACE_LINE(125);
  if (ctl.repo_name.trim().empty()) {
    controller__show_toast(ctl, ben::String("Repository name is required"), true);
    return;
  }
  BEN_TRACE_LINE(128);
  auto r = Repo{ctl.repo_edit_id, ctl.repo_name.trim(), ctl.repo_kind, {}, {}, ctl.repo_rclone_remote, ctl.repo_rclone_path, ctl.repo_uri, {}, ctl.repo_pw_file, {}, ctl.repo_auto_unlock, MaintenanceSchedule{ctl.repo_prune_on, {}, {}}, CheckSchedule{ctl.repo_check_on, {}, {}}, {}};
  BEN_TRACE_LINE(140);
  if ((!ctl.repo_pw_file.trim().empty())) {
    r.password_source = ben::String("file");
  }
  BEN_TRACE_LINE(142);
  auto saved = core_config__upsert_repo(ctl.cfg, r);
  BEN_TRACE_LINE(143);
  if ((!ctl.repo_pw.trim().empty())) {
    (void)(core_secrets__save_password(saved.id, saved.name, ctl.repo_pw));
  }
  BEN_TRACE_LINE(145);
  (void)(core_config__save(ctl.cfg));
  BEN_TRACE_LINE(146);
  if (ctl.cfg.settings.systemd_auto_sync) {
    (void)(core_systemd__sync_timers(ctl.cfg));
  }
  BEN_TRACE_LINE(148);
  ctl.active_sheet = ben::String("");
  BEN_TRACE_LINE(149);
  ctl.active_page = ben::String("repo");
  BEN_TRACE_LINE(150);
  ctl.selected_id = saved.id;
  BEN_TRACE_LINE(151);
  controller__refresh_state(ctl);
  BEN_TRACE_LINE(152);
  controller__show_toast(ctl, (ben::String("Saved repository '") + ben::to_str(saved.name) + ben::String("'")), false);
}

void bridge___save_plan(CairnController& ctl) {
  BEN_TRACE_FN("bridge___save_plan", "src/bridge.ben", 154);
  BEN_TRACE_LINE(155);
  if (ctl.plan_name.trim().empty()) {
    controller__show_toast(ctl, ben::String("Plan name is required"), true);
    return;
  }
  BEN_TRACE_LINE(158);
  ben::Array<ben::String> ps;
  BEN_TRACE_LINE(159);
  { auto __ben_iter = ben::str_split(ctl.plan_paths_csv, ben::String(","));
  for (const auto& part : __ben_iter) {
    auto t = part.trim();
    if ((!t.empty())) {
      ps.push_back(t);
    }
  } }
  BEN_TRACE_LINE(163);
  ben::Array<ben::String> ex;
  BEN_TRACE_LINE(164);
  { auto __ben_iter = ben::str_split(ctl.plan_excludes_csv, ben::String(","));
  for (const auto& part : __ben_iter) {
    auto t = part.trim();
    if ((!t.empty())) {
      ex.push_back(t);
    }
  } }
  BEN_TRACE_LINE(168);
  auto saved = core_config__upsert_plan(ctl.cfg, Plan{ctl.plan_edit_id, ctl.plan_name.trim(), ctl.plan_repo_id, ben::move(ps), ben::move(ex), {}, {}, {}, Schedule{(ctl.plan_sched_preset != ben::String("manual")), ctl.plan_sched_preset, ctl.plan_sched_time, {}, {}, {}, {}, {}, {}}, Retention{{}, {}, ctl.plan_keep_daily, ctl.plan_keep_weekly, {}, {}, {}, ctl.plan_prune_after}, {}, {}});
  BEN_TRACE_LINE(177);
  (void)(core_config__save(ctl.cfg));
  BEN_TRACE_LINE(178);
  if (ctl.cfg.settings.systemd_auto_sync) {
    (void)(core_systemd__sync_timers(ctl.cfg));
  }
  BEN_TRACE_LINE(180);
  ctl.active_sheet = ben::String("");
  BEN_TRACE_LINE(181);
  ctl.active_page = ben::String("plan");
  BEN_TRACE_LINE(182);
  ctl.selected_id = saved.id;
  BEN_TRACE_LINE(183);
  controller__refresh_state(ctl);
  BEN_TRACE_LINE(184);
  controller__show_toast(ctl, (ben::String("Saved backup plan '") + ben::to_str(saved.name) + ben::String("'")), false);
}

void bridge___save_btrfs(CairnController& ctl) {
  BEN_TRACE_FN("bridge___save_btrfs", "src/bridge.ben", 186);
  BEN_TRACE_LINE(187);
  if (ctl.btrfs_name.trim().empty()) {
    controller__show_toast(ctl, ben::String("Btrfs plan name is required"), true);
    return;
  }
  BEN_TRACE_LINE(190);
  auto saved = core_config__upsert_btrfs_plan(ctl.cfg, BtrfsPlan{ctl.btrfs_edit_id, ctl.btrfs_name.trim(), ctl.btrfs_source.trim(), ctl.btrfs_dest.trim(), ctl.btrfs_ro, ctl.btrfs_pkexec, Schedule{(ctl.btrfs_sched != ben::String("manual")), ctl.btrfs_sched, ben::String("00:00"), {}, {}, {}, {}, {}, {}}, {}, {}, {}, {}, {}, {}});
  BEN_TRACE_LINE(199);
  (void)(core_config__save(ctl.cfg));
  BEN_TRACE_LINE(200);
  if (ctl.cfg.settings.systemd_auto_sync) {
    (void)(core_systemd__sync_timers(ctl.cfg));
  }
  BEN_TRACE_LINE(202);
  ctl.active_sheet = ben::String("");
  BEN_TRACE_LINE(203);
  ctl.active_page = ben::String("btrfs");
  BEN_TRACE_LINE(204);
  ctl.selected_id = saved.id;
  BEN_TRACE_LINE(205);
  controller__refresh_state(ctl);
  BEN_TRACE_LINE(206);
  controller__show_toast(ctl, (ben::String("Saved Btrfs plan '") + ben::to_str(saved.name) + ben::String("'")), false);
}

void bridge___save_settings(CairnController& ctl) {
  BEN_TRACE_FN("bridge___save_settings", "src/bridge.ben", 208);
  BEN_TRACE_LINE(209);
  ctl.cfg.settings.appearance = ctl.set_appearance;
  BEN_TRACE_LINE(210);
  ctl.cfg.settings.restic_binary = ctl.set_restic_bin.trim();
  BEN_TRACE_LINE(211);
  ctl.cfg.settings.rclone_binary = ctl.set_rclone_bin.trim();
  BEN_TRACE_LINE(212);
  ctl.cfg.settings.notify_success = ctl.set_notify_ok;
  BEN_TRACE_LINE(213);
  ctl.cfg.settings.notify_error = ctl.set_notify_err;
  BEN_TRACE_LINE(214);
  ctl.cfg.settings.systemd_auto_sync = ctl.set_auto_sync;
  BEN_TRACE_LINE(215);
  if ((ctl.set_appearance == ben::String("light"))) {
    ctl.dark_theme = false;
  } else {
    if ((ctl.set_appearance == ben::String("dark"))) {
      ctl.dark_theme = true;
    }
  }
  BEN_TRACE_LINE(219);
  (void)(core_config__save(ctl.cfg));
  BEN_TRACE_LINE(220);
  ctl.active_sheet = ben::String("");
  BEN_TRACE_LINE(221);
  controller__refresh_state(ctl);
  BEN_TRACE_LINE(222);
  controller__show_toast(ctl, ben::String("Settings saved"), false);
}

void bridge___open_browser(CairnController& ctl, bool is_btrfs, const ben::String& rid, const ben::String& sid) {
  BEN_TRACE_FN("bridge___open_browser", "src/bridge.ben", 224);
  BEN_TRACE_LINE(225);
  ctl.browser_is_btrfs = is_btrfs;
  BEN_TRACE_LINE(226);
  ctl.browser_repo_id = rid;
  BEN_TRACE_LINE(227);
  ctl.browser_snap_id = sid;
  BEN_TRACE_LINE(228);
  ctl.browser_path = ben::String("/");
  BEN_TRACE_LINE(229);
  ctl.browser_selected = ben::String("");
  BEN_TRACE_LINE(230);
  ctl.browser_nodes = {};
  BEN_TRACE_LINE(231);
  if ((!is_btrfs)) {
    auto ro = core_config__find_repo(ctl.cfg, rid);
    if (ro.is_some()) {
      auto nr = core_mount_browse__browse_snapshot_dir(ctl.cfg, ro.unwrap(), sid, ben::String("/"));
      if (static_cast<bool>(nr)) {
        ctl.browser_nodes = nr.unwrap();
      }
    }
  }
  BEN_TRACE_LINE(237);
  ctl.active_sheet = ben::String("browser");
  BEN_TRACE_LINE(238);
  ctl.focused_field = ben::String("browser_target");
}

void bridge__cairn_bridge_dispatch(CairnController& ctl, const ben::String& act) {
  BEN_TRACE_FN("bridge__cairn_bridge_dispatch", "src/bridge.ben", 240);
  BEN_TRACE_LINE(241);
  if (act.empty()) {
    return;
  }
  BEN_TRACE_LINE(245);
  if ((act == ben::String("window:close"))) {
    ctl.should_quit = true;
    return;
  }
  BEN_TRACE_LINE(248);
  if ((act == ben::String("window:minimize"))) {
    ui__ui_window_minimize();
    return;
  }
  BEN_TRACE_LINE(251);
  if ((act == ben::String("window:maximize"))) {
    ui__ui_window_toggle_maximize();
    return;
  }
  BEN_TRACE_LINE(254);
  if ((act == ben::String("window:drag"))) {
    ui__ui_window_start_move();
    return;
  }
  BEN_TRACE_LINE(259);
  if ((act == ben::String("toast:close"))) {
    ctl.toast_msg = ben::String("");
    return;
  }
  BEN_TRACE_LINE(262);
  if ((act == ben::String("menu:close"))) {
    ctl.show_app_menu = false;
    ctl.app_menu_sub = ben::String("");
    return;
  }
  BEN_TRACE_LINE(266);
  if ((act == ben::String("sheet:close"))) {
    ctl.active_sheet = ben::String("");
    ctl.focused_field = ben::String("");
    return;
  }
  BEN_TRACE_LINE(270);
  if ((act == ben::String("menu:toggle"))) {
    ctl.show_app_menu = (!ctl.show_app_menu);
    ctl.app_menu_sub = ben::String("");
    return;
  }
  BEN_TRACE_LINE(274);
  if (ben::str_starts_with(act, ben::String("menusub:"))) {
    auto sub = ben::ben_slice(act, static_cast<int64_t>(8LL), static_cast<int64_t>(act.size()));
    if ((ctl.app_menu_sub == sub)) {
      ctl.app_menu_sub = ben::String("");
    } else {
      ctl.app_menu_sub = ben::move(sub);
    }
    return;
  }
  BEN_TRACE_LINE(283);
  if ((act == ben::String("sidebar:toggle"))) {
    ctl.sidebar_open = (!ctl.sidebar_open);
    return;
  }
  BEN_TRACE_LINE(288);
  if (ben::str_starts_with(act, ben::String("nav:"))) {
    ctl.show_app_menu = false;
    auto rest = ben::ben_slice(act, static_cast<int64_t>(4LL), static_cast<int64_t>(act.size()));
    ctl.scroll_y = static_cast<int64_t>(0LL);
    if (ben::str_starts_with(rest, ben::String("plan:"))) {
      ctl.active_page = ben::String("plan");
      ctl.selected_id = ben::ben_slice(rest, static_cast<int64_t>(5LL), static_cast<int64_t>(rest.size()));
    } else {
      if (ben::str_starts_with(rest, ben::String("repo:"))) {
        ctl.active_page = ben::String("repo");
        ctl.selected_id = ben::ben_slice(rest, static_cast<int64_t>(5LL), static_cast<int64_t>(rest.size()));
      } else {
        if (ben::str_starts_with(rest, ben::String("btrfs:"))) {
          ctl.active_page = ben::String("btrfs");
          ctl.selected_id = ben::ben_slice(rest, static_cast<int64_t>(6LL), static_cast<int64_t>(rest.size()));
        } else {
          ctl.active_page = ben::move(rest);
          ctl.selected_id = ben::String("");
        }
      }
    }
    controller__refresh_state(ctl);
    return;
  }
  BEN_TRACE_LINE(308);
  if (ben::str_starts_with(act, ben::String("focus:"))) {
    ctl.focused_field = ben::ben_slice(act, static_cast<int64_t>(6LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(313);
  if ((act == ben::String("action:refresh"))) {
    ctl.show_app_menu = false;
    controller__refresh_state(ctl);
    controller__show_toast(ctl, ben::String("Status refreshed"), false);
    return;
  }
  BEN_TRACE_LINE(318);
  if ((act == ben::String("action:settings"))) {
    ctl.show_app_menu = false;
    bridge___open_settings(ctl);
    return;
  }
  BEN_TRACE_LINE(322);
  if ((act == ben::String("action:about"))) {
    ctl.show_app_menu = false;
    controller__show_toast(ctl, ben::String("Cairn 0.1.0 — Restic, Hearth rclone, and Btrfs backup manager"), false);
    return;
  }
  BEN_TRACE_LINE(326);
  if ((act == ben::String("action:help"))) {
    ctl.show_app_menu = false;
    ctl.help_tab = static_cast<int64_t>(0LL);
    ctl.active_sheet = ben::String("help");
    return;
  }
  BEN_TRACE_LINE(331);
  if ((act == ben::String("action:shortcuts"))) {
    ctl.show_app_menu = false;
    ctl.help_tab = static_cast<int64_t>(1LL);
    ctl.active_sheet = ben::String("help");
    return;
  }
  BEN_TRACE_LINE(336);
  if (ben::str_starts_with(act, ben::String("helptab:"))) {
    ctl.help_tab = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::ben_slice(act, static_cast<int64_t>(8LL), static_cast<int64_t>(act.size())))), static_cast<int64_t>(0LL));
    return;
  }
  BEN_TRACE_LINE(339);
  if ((act == ben::String("action:add_repo"))) {
    ctl.show_app_menu = false;
    bridge___open_new_repo(ctl);
    return;
  }
  BEN_TRACE_LINE(343);
  if ((act == ben::String("action:new_plan"))) {
    ctl.show_app_menu = false;
    bridge___open_new_plan(ctl, ben::String(""));
    return;
  }
  BEN_TRACE_LINE(347);
  if (ben::str_starts_with(act, ben::String("action:new_plan_repo:"))) {
    bridge___open_new_plan(ctl, ben::ben_slice(act, static_cast<int64_t>(21LL), static_cast<int64_t>(act.size())));
    return;
  }
  BEN_TRACE_LINE(350);
  if ((act == ben::String("action:new_btrfs"))) {
    ctl.show_app_menu = false;
    bridge___open_new_btrfs(ctl);
    return;
  }
  BEN_TRACE_LINE(354);
  if (ben::str_starts_with(act, ben::String("action:edit_repo:"))) {
    bridge___open_edit_repo(ctl, ben::ben_slice(act, static_cast<int64_t>(17LL), static_cast<int64_t>(act.size())));
    return;
  }
  BEN_TRACE_LINE(357);
  if (ben::str_starts_with(act, ben::String("action:edit_plan:"))) {
    bridge___open_edit_plan(ctl, ben::ben_slice(act, static_cast<int64_t>(17LL), static_cast<int64_t>(act.size())));
    return;
  }
  BEN_TRACE_LINE(360);
  if (ben::str_starts_with(act, ben::String("action:edit_btrfs:"))) {
    bridge___open_edit_btrfs(ctl, ben::ben_slice(act, static_cast<int64_t>(18LL), static_cast<int64_t>(act.size())));
    return;
  }
  BEN_TRACE_LINE(363);
  if ((act == ben::String("action:sync_timers"))) {
    ctl.show_app_menu = false;
    auto rep = core_systemd__sync_timers(ctl.cfg);
    controller__refresh_state(ctl);
    controller__show_toast(ctl, (ben::String("Synced ") + ben::to_str(__ben_field_or_len(rep.enabled)) + ben::String(" scheduled timer(s)")), false);
    return;
  }
  BEN_TRACE_LINE(369);
  if ((act == ben::String("action:hearth_drives"))) {
    ctl.show_app_menu = false;
    (void)(core_rclone__open_hearth_cloud_drives(ben::String("clouddrives:add")));
    return;
  }
  BEN_TRACE_LINE(375);
  if (ben::str_starts_with(act, ben::String("backup:"))) {
    auto pid = ben::ben_slice(act, static_cast<int64_t>(7LL), static_cast<int64_t>(act.size()));
    auto po = core_config__find_plan(ctl.cfg, pid);
    if (po.is_some()) {
      auto r = core_restic__run_plan(ctl.cfg, po.unwrap(), ben::String("manual"), false);
      controller__refresh_state(ctl);
      if (static_cast<bool>(r)) {
        controller__show_toast(ctl, (ben::String("Backup complete: ") + ben::to_str(po.unwrap().name)), false);
      } else {
        controller__show_toast(ctl, ben::String("Backup failed (see Activity log)"), true);
      }
    }
    return;
  }
  BEN_TRACE_LINE(386);
  if (ben::str_starts_with(act, ben::String("dryrun:"))) {
    auto pid = ben::ben_slice(act, static_cast<int64_t>(7LL), static_cast<int64_t>(act.size()));
    auto po = core_config__find_plan(ctl.cfg, pid);
    if (po.is_some()) {
      auto r = core_restic__run_plan(ctl.cfg, po.unwrap(), ben::String("manual"), true);
      controller__refresh_state(ctl);
      if (static_cast<bool>(r)) {
        controller__show_toast(ctl, (ben::String("Dry run complete: ") + ben::to_str(po.unwrap().name)), false);
      } else {
        controller__show_toast(ctl, ben::String("Dry run failed"), true);
      }
    }
    return;
  }
  BEN_TRACE_LINE(397);
  if (ben::str_starts_with(act, ben::String("forget_plan:"))) {
    auto pid = ben::ben_slice(act, static_cast<int64_t>(12LL), static_cast<int64_t>(act.size()));
    auto po = core_config__find_plan(ctl.cfg, pid);
    if (po.is_some()) {
      auto ro = core_config__find_repo(ctl.cfg, po.unwrap().repo_id);
      if (ro.is_some()) {
        auto r = core_restic__forget_plan(ctl.cfg, ro.unwrap(), po.unwrap(), ben::String("manual"));
        controller__refresh_state(ctl);
        if (static_cast<bool>(r)) {
          controller__show_toast(ctl, ben::String("Retention policy applied"), false);
        } else {
          controller__show_toast(ctl, ben::String("Retention failed"), true);
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(410);
  if (ben::str_starts_with(act, ben::String("repo_op:"))) {
    auto rest = ben::ben_slice(act, static_cast<int64_t>(8LL), static_cast<int64_t>(act.size()));
    auto parts = ben::str_split(rest, ben::String(":"));
    if ((__ben_field_or_len(parts) >= static_cast<int64_t>(2LL))) {
      auto op = ben::get_idx<0>(parts);
      auto rid = ben::get_idx<1>(parts);
      auto ro = core_config__find_repo(ctl.cfg, rid);
      if (ro.is_some()) {
        auto rp = ro.unwrap();
        if ((op == ben::String("refresh"))) {
          (void)(core_restic__refresh_snapshots(ctl.cfg, rp));
          (void)(core_restic__stats_repo(ctl.cfg, rp));
          controller__refresh_state(ctl);
          controller__show_toast(ctl, ben::String("Repository refreshed"), false);
        } else {
          if ((op == ben::String("check"))) {
            auto r = core_restic__check_repo(ctl.cfg, rp, ben::String(""), ben::String("manual"));
            controller__refresh_state(ctl);
            if (static_cast<bool>(r)) {
              controller__show_toast(ctl, ben::String("Integrity check complete"), false);
            } else {
              controller__show_toast(ctl, ben::String("Check failed"), true);
            }
          } else {
            if ((op == ben::String("prune"))) {
              auto r = core_restic__prune_repo(ctl.cfg, rp, ben::String("manual"));
              controller__refresh_state(ctl);
              if (static_cast<bool>(r)) {
                controller__show_toast(ctl, ben::String("Repository pruned"), false);
              } else {
                controller__show_toast(ctl, ben::String("Prune failed"), true);
              }
            } else {
              if ((op == ben::String("stats"))) {
                auto r = core_restic__stats_repo(ctl.cfg, rp);
                controller__refresh_state(ctl);
                if (static_cast<bool>(r)) {
                  controller__show_toast(ctl, ben::String("Repository stats updated"), false);
                } else {
                  controller__show_toast(ctl, ben::String("Stats failed"), true);
                }
              } else {
                if ((op == ben::String("unlock"))) {
                  auto r = core_restic__unlock_repo(ctl.cfg, rp, ben::String("manual"));
                  controller__refresh_state(ctl);
                  if (static_cast<bool>(r)) {
                    controller__show_toast(ctl, ben::String("Repository unlocked"), false);
                  } else {
                    controller__show_toast(ctl, ben::String("Unlock failed"), true);
                  }
                }
              }
            }
          }
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(455);
  if (ben::str_starts_with(act, ben::String("btrfs_snap:"))) {
    auto bid = ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size()));
    auto bo = core_config__find_btrfs_plan(ctl.cfg, bid);
    if (bo.is_some()) {
      auto r = core_btrfs__take_snapshot(ctl.cfg, bo.unwrap(), ben::String("manual"));
      controller__refresh_state(ctl);
      if (static_cast<bool>(r)) {
        controller__show_toast(ctl, (ben::String("Snapshot created: ") + ben::to_str(r.unwrap().name)), false);
      } else {
        controller__show_toast(ctl, ben::String("Btrfs snapshot failed"), true);
      }
    }
    return;
  }
  BEN_TRACE_LINE(466);
  if (ben::str_starts_with(act, ben::String("btrfs_ret:"))) {
    auto bid = ben::ben_slice(act, static_cast<int64_t>(10LL), static_cast<int64_t>(act.size()));
    auto bo = core_config__find_btrfs_plan(ctl.cfg, bid);
    if (bo.is_some()) {
      auto removed = core_btrfs__apply_retention(bo.unwrap());
      controller__refresh_state(ctl);
      controller__show_toast(ctl, (ben::String("Retention removed ") + ben::to_str(removed) + ben::String(" older snapshot(s)")), false);
    }
    return;
  }
  BEN_TRACE_LINE(476);
  if (ben::str_starts_with(act, ben::String("actfilter:"))) {
    ctl.activity_filter = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::ben_slice(act, static_cast<int64_t>(10LL), static_cast<int64_t>(act.size())))), static_cast<int64_t>(0LL));
    return;
  }
  BEN_TRACE_LINE(479);
  if (ben::str_starts_with(act, ben::String("repotab:"))) {
    ctl.repo_tab = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::ben_slice(act, static_cast<int64_t>(8LL), static_cast<int64_t>(act.size())))), static_cast<int64_t>(0LL));
    return;
  }
  BEN_TRACE_LINE(482);
  if (ben::str_starts_with(act, ben::String("plantab:"))) {
    ctl.plan_tab = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::ben_slice(act, static_cast<int64_t>(8LL), static_cast<int64_t>(act.size())))), static_cast<int64_t>(0LL));
    return;
  }
  BEN_TRACE_LINE(485);
  if ((act == ben::String("act:clear_errors"))) {
    auto db = core_db__open_db();
    auto n = core_db__clear_errors(db);
    sqlite__close(db);
    controller__refresh_state(ctl);
    controller__show_toast(ctl, (ben::String("Cleared ") + ben::to_str(n) + ben::String(" error(s)")), false);
    return;
  }
  BEN_TRACE_LINE(492);
  if ((act == ben::String("act:clear_history_ask"))) {
    ctl.confirm_title = ben::String("Clear activity history?");
    ctl.confirm_msg = ben::String("Removes all completed and failed operation logs from Cairn's history. Backups and snapshots are untouched.");
    ctl.confirm_ok = ben::String("Clear History");
    ctl.confirm_action = ben::String("confirm:clear_history");
    ctl.active_sheet = ben::String("confirm");
    return;
  }
  BEN_TRACE_LINE(499);
  if (ben::str_starts_with(act, ben::String("op_del:"))) {
    auto oid = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::ben_slice(act, static_cast<int64_t>(7LL), static_cast<int64_t>(act.size())))), static_cast<int64_t>(0LL));
    auto db = core_db__open_db();
    core_db__delete_operation(db, oid);
    sqlite__close(db);
    controller__refresh_state(ctl);
    controller__show_toast(ctl, ben::String("Removed activity entry"), false);
    return;
  }
  BEN_TRACE_LINE(507);
  if (ben::str_starts_with(act, ben::String("oplog:"))) {
    auto oid = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::ben_slice(act, static_cast<int64_t>(6LL), static_cast<int64_t>(act.size())))), static_cast<int64_t>(0LL));
    { auto __ben_iter = ctl.operations;
    for (const auto& op : __ben_iter) {
      if ((op.id == oid)) {
        ctl.oplog_op = op;
        ctl.active_sheet = ben::String("oplog");
        break;
      }
    } }
    return;
  }
  BEN_TRACE_LINE(515);
  if (ben::str_starts_with(act, ben::String("inspect_timer:"))) {
    auto unit = ben::ben_slice(act, static_cast<int64_t>(14LL), static_cast<int64_t>(act.size()));
    { auto __ben_iter = ctl.timers;
    for (const auto& t : __ben_iter) {
      if ((t.unit == unit)) {
        ctl.inspected_unit_title = t.unit;
        auto tf_txt = core_systemd__read_unit_file(t.timer_file);
        auto sf_txt = core_systemd__read_unit_file(t.service_file);
        ctl.inspected_unit_text = (ben::String("# ") + ben::to_str(t.timer_file) + ben::String("\n") + ben::to_str(tf_txt) + ben::String("\n# ") + ben::to_str(t.service_file) + ben::String("\n") + ben::to_str(sf_txt));
        break;
      }
    } }
    return;
  }
  BEN_TRACE_LINE(525);
  if ((act == ben::String("inspect_timer_close"))) {
    ctl.inspected_unit_title = ben::String("");
    ctl.inspected_unit_text = ben::String("");
    return;
  }
  BEN_TRACE_LINE(531);
  if (ben::str_starts_with(act, ben::String("console:"))) {
    auto rid = ben::ben_slice(act, static_cast<int64_t>(8LL), static_cast<int64_t>(act.size()));
    ctl.console_repo_id = ben::move(rid);
    ctl.console_output = ben::String("");
    ctl.active_sheet = ben::String("console");
    ctl.focused_field = ben::String("console_cmd");
    return;
  }
  BEN_TRACE_LINE(538);
  if ((act == ben::String("console:run"))) {
    auto ro = core_config__find_repo(ctl.cfg, ctl.console_repo_id);
    if ((ro.is_some() && (!ctl.console_cmd.trim().empty()))) {
      auto parts = ben::str_split(ctl.console_cmd.trim(), ben::String(" "));
      auto res = core_restic__raw_command(ctl.cfg, ro.unwrap(), parts);
      if (static_cast<bool>(res)) {
        ctl.console_output = ben::get_idx<1>(res.unwrap());
      } else {
        ctl.console_output = ben::String("Error executing restic command.");
      }
      controller__refresh_state(ctl);
    }
    return;
  }
  BEN_TRACE_LINE(551);
  if (ben::str_starts_with(act, ben::String("browse:"))) {
    auto rest = ben::ben_slice(act, static_cast<int64_t>(7LL), static_cast<int64_t>(act.size()));
    auto parts = ben::str_split(rest, ben::String(":"));
    if ((__ben_field_or_len(parts) >= static_cast<int64_t>(2LL))) {
      bridge___open_browser(ctl, false, ben::get_idx<0>(parts), ben::get_idx<1>(parts));
    }
    return;
  }
  BEN_TRACE_LINE(557);
  if (ben::str_starts_with(act, ben::String("browsenode:"))) {
    auto p = ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size()));
    ctl.browser_selected = ben::move(p);
    return;
  }
  BEN_TRACE_LINE(561);
  if ((act == ben::String("browser:restore"))) {
    if (((!ctl.browser_is_btrfs) && (!ctl.browser_repo_id.empty()))) {
      auto ro = core_config__find_repo(ctl.cfg, ctl.browser_repo_id);
      if (ro.is_some()) {
        ben::Array<ben::String> incs;
        if ((!ctl.browser_selected.empty())) {
          incs.push_back(ctl.browser_selected);
        }
        auto r = core_restic__restore_snapshot(ctl.cfg, ro.unwrap(), ctl.browser_snap_id, ctl.browser_target, incs, ben::String("gui"));
        controller__refresh_state(ctl);
        ctl.active_sheet = ben::String("");
        if (static_cast<bool>(r)) {
          controller__show_toast(ctl, (ben::String("Restored to ") + ben::to_str(ctl.browser_target)), false);
        } else {
          controller__show_toast(ctl, ben::String("Restore failed"), true);
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(578);
  if (ben::str_starts_with(act, ben::String("del_repo_ask:"))) {
    auto rid = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    ctl.confirm_title = ben::String("Remove repository?");
    ctl.confirm_msg = ben::String("Only Cairn's local reference and password are removed. Your encrypted restic data stays untouched.");
    ctl.confirm_ok = ben::String("Remove Repository");
    ctl.confirm_action = (ben::String("confirm:del_repo:") + ben::to_str(rid));
    ctl.active_sheet = ben::String("confirm");
    return;
  }
  BEN_TRACE_LINE(586);
  if (ben::str_starts_with(act, ben::String("del_plan_ask:"))) {
    auto pid = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    ctl.confirm_title = ben::String("Delete backup plan?");
    ctl.confirm_msg = ben::String("Removes the plan and its systemd timer. Existing snapshots in the repository are kept.");
    ctl.confirm_ok = ben::String("Delete Plan");
    ctl.confirm_action = (ben::String("confirm:del_plan:") + ben::to_str(pid));
    ctl.active_sheet = ben::String("confirm");
    return;
  }
  BEN_TRACE_LINE(594);
  if (ben::str_starts_with(act, ben::String("del_btrfs_ask:"))) {
    auto bid = ben::ben_slice(act, static_cast<int64_t>(14LL), static_cast<int64_t>(act.size()));
    ctl.confirm_title = ben::String("Delete Btrfs plan?");
    ctl.confirm_msg = ben::String("Removes the Btrfs plan and its systemd timer. Existing snapshots on disk are NOT deleted.");
    ctl.confirm_ok = ben::String("Delete Plan");
    ctl.confirm_action = (ben::String("confirm:del_btrfs:") + ben::to_str(bid));
    ctl.active_sheet = ben::String("confirm");
    return;
  }
  BEN_TRACE_LINE(602);
  if ((act == ben::String("confirm:ok"))) {
    auto ca = ctl.confirm_action;
    ctl.active_sheet = ben::String("");
    if ((ca == ben::String("confirm:clear_history"))) {
      auto db = core_db__open_db();
      auto n = core_db__clear_operations(db);
      sqlite__close(db);
      controller__refresh_state(ctl);
      controller__show_toast(ctl, (ben::String("Cleared ") + ben::to_str(n) + ben::String(" history entries")), false);
    } else {
      if (ben::str_starts_with(ca, ben::String("confirm:del_repo:"))) {
        auto rid = ben::ben_slice(ca, static_cast<int64_t>(17LL), static_cast<int64_t>(ca.size()));
        (void)(core_config__remove_repo(ctl.cfg, rid));
        (void)(core_config__save(ctl.cfg));
        core_secrets__delete_password(rid);
        if (ctl.cfg.settings.systemd_auto_sync) {
          (void)(core_systemd__sync_timers(ctl.cfg));
        }
        ctl.active_page = ben::String("overview");
        ctl.selected_id = ben::String("");
        controller__refresh_state(ctl);
        controller__show_toast(ctl, ben::String("Repository removed"), false);
      } else {
        if (ben::str_starts_with(ca, ben::String("confirm:del_plan:"))) {
          auto pid = ben::ben_slice(ca, static_cast<int64_t>(17LL), static_cast<int64_t>(ca.size()));
          (void)(core_config__remove_plan(ctl.cfg, pid));
          (void)(core_config__save(ctl.cfg));
          if (ctl.cfg.settings.systemd_auto_sync) {
            (void)(core_systemd__sync_timers(ctl.cfg));
          }
          ctl.active_page = ben::String("overview");
          ctl.selected_id = ben::String("");
          controller__refresh_state(ctl);
          controller__show_toast(ctl, ben::String("Backup plan deleted"), false);
        } else {
          if (ben::str_starts_with(ca, ben::String("confirm:del_btrfs:"))) {
            auto bid = ben::ben_slice(ca, static_cast<int64_t>(18LL), static_cast<int64_t>(ca.size()));
            (void)(core_config__remove_btrfs_plan(ctl.cfg, bid));
            (void)(core_config__save(ctl.cfg));
            if (ctl.cfg.settings.systemd_auto_sync) {
              (void)(core_systemd__sync_timers(ctl.cfg));
            }
            ctl.active_page = ben::String("overview");
            ctl.selected_id = ben::String("");
            controller__refresh_state(ctl);
            controller__show_toast(ctl, ben::String("Btrfs plan deleted"), false);
          }
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(645);
  if ((act == ben::String("repoform:kind:rclone"))) {
    ctl.repo_kind = ben::String("rclone");
    return;
  }
  BEN_TRACE_LINE(648);
  if ((act == ben::String("repoform:kind:local"))) {
    ctl.repo_kind = ben::String("local");
    return;
  }
  BEN_TRACE_LINE(651);
  if ((act == ben::String("repoform:kind:s3"))) {
    ctl.repo_kind = ben::String("s3");
    return;
  }
  BEN_TRACE_LINE(654);
  if ((act == ben::String("repoform:kind:b2"))) {
    ctl.repo_kind = ben::String("b2");
    return;
  }
  BEN_TRACE_LINE(657);
  if ((act == ben::String("repoform:genpw"))) {
    ctl.repo_pw = core_secrets__generate_password();
    return;
  }
  BEN_TRACE_LINE(660);
  if ((act == ben::String("repoform:auto_unlock"))) {
    ctl.repo_auto_unlock = (!ctl.repo_auto_unlock);
    return;
  }
  BEN_TRACE_LINE(663);
  if ((act == ben::String("repoform:prune_on"))) {
    ctl.repo_prune_on = (!ctl.repo_prune_on);
    return;
  }
  BEN_TRACE_LINE(666);
  if ((act == ben::String("repoform:check_on"))) {
    ctl.repo_check_on = (!ctl.repo_check_on);
    return;
  }
  BEN_TRACE_LINE(669);
  if ((act == ben::String("repoform:save"))) {
    bridge___save_repo(ctl);
    return;
  }
  BEN_TRACE_LINE(673);
  if (ben::str_starts_with(act, ben::String("planform:sched:"))) {
    ctl.plan_sched_preset = ben::ben_slice(act, static_cast<int64_t>(15LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(676);
  if ((act == ben::String("planform:prune_after"))) {
    ctl.plan_prune_after = (!ctl.plan_prune_after);
    return;
  }
  BEN_TRACE_LINE(679);
  if ((act == ben::String("planform:save"))) {
    bridge___save_plan(ctl);
    return;
  }
  BEN_TRACE_LINE(683);
  if (ben::str_starts_with(act, ben::String("btrfsform:sched:"))) {
    ctl.btrfs_sched = ben::ben_slice(act, static_cast<int64_t>(16LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(686);
  if ((act == ben::String("btrfsform:ro"))) {
    ctl.btrfs_ro = (!ctl.btrfs_ro);
    return;
  }
  BEN_TRACE_LINE(689);
  if ((act == ben::String("btrfsform:pkexec"))) {
    ctl.btrfs_pkexec = (!ctl.btrfs_pkexec);
    return;
  }
  BEN_TRACE_LINE(692);
  if ((act == ben::String("btrfsform:save"))) {
    bridge___save_btrfs(ctl);
    return;
  }
  BEN_TRACE_LINE(696);
  if (ben::str_starts_with(act, ben::String("setform:app:"))) {
    ctl.set_appearance = ben::ben_slice(act, static_cast<int64_t>(12LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(699);
  if ((act == ben::String("setform:notify_ok"))) {
    ctl.set_notify_ok = (!ctl.set_notify_ok);
    return;
  }
  BEN_TRACE_LINE(702);
  if ((act == ben::String("setform:notify_err"))) {
    ctl.set_notify_err = (!ctl.set_notify_err);
    return;
  }
  BEN_TRACE_LINE(705);
  if ((act == ben::String("setform:auto_sync"))) {
    ctl.set_auto_sync = (!ctl.set_auto_sync);
    return;
  }
  BEN_TRACE_LINE(708);
  if ((act == ben::String("setform:save"))) {
    bridge___save_settings(ctl);
    return;
  }
}

void bridge__cairn_bridge_key_input(CairnController& ctl, int64_t kc, const ben::String& ch) {
  BEN_TRACE_FN("bridge__cairn_bridge_key_input", "src/bridge.ben", 712);
  BEN_TRACE_LINE(713);
  if (((kc == static_cast<int64_t>(1LL)) || (kc == static_cast<int64_t>(27LL)))) {
    if (ctl.show_app_menu) {
      ctl.show_app_menu = false;
      ctl.app_menu_sub = ben::String("");
      return;
    }
    if ((!ctl.active_sheet.empty())) {
      ctl.active_sheet = ben::String("");
      ctl.focused_field = ben::String("");
      return;
    }
  }
  BEN_TRACE_LINE(722);
  if (ctl.focused_field.empty()) {
    return;
  }
  BEN_TRACE_LINE(724);
  { auto __m = (ctl.focused_field); bool __matched = false;
  if (!__matched && (__m == ben::String("activity_search"))) {
    __matched = true;
    ctl.activity_search = ui__ui_key_edit(ctl.activity_search, kc, ch);
  }
  if (!__matched && (__m == ben::String("repo_name"))) {
    __matched = true;
    ctl.repo_name = ui__ui_key_edit(ctl.repo_name, kc, ch);
  }
  if (!__matched && (__m == ben::String("repo_rclone_remote"))) {
    __matched = true;
    ctl.repo_rclone_remote = ui__ui_key_edit(ctl.repo_rclone_remote, kc, ch);
  }
  if (!__matched && (__m == ben::String("repo_rclone_path"))) {
    __matched = true;
    ctl.repo_rclone_path = ui__ui_key_edit(ctl.repo_rclone_path, kc, ch);
  }
  if (!__matched && (__m == ben::String("repo_uri"))) {
    __matched = true;
    ctl.repo_uri = ui__ui_key_edit(ctl.repo_uri, kc, ch);
  }
  if (!__matched && (__m == ben::String("repo_pw"))) {
    __matched = true;
    ctl.repo_pw = ui__ui_key_edit(ctl.repo_pw, kc, ch);
  }
  if (!__matched && (__m == ben::String("repo_pw_file"))) {
    __matched = true;
    ctl.repo_pw_file = ui__ui_key_edit(ctl.repo_pw_file, kc, ch);
  }
  if (!__matched && (__m == ben::String("plan_name"))) {
    __matched = true;
    ctl.plan_name = ui__ui_key_edit(ctl.plan_name, kc, ch);
  }
  if (!__matched && (__m == ben::String("plan_repo_id"))) {
    __matched = true;
    ctl.plan_repo_id = ui__ui_key_edit(ctl.plan_repo_id, kc, ch);
  }
  if (!__matched && (__m == ben::String("plan_paths_csv"))) {
    __matched = true;
    ctl.plan_paths_csv = ui__ui_key_edit(ctl.plan_paths_csv, kc, ch);
  }
  if (!__matched && (__m == ben::String("plan_excludes_csv"))) {
    __matched = true;
    ctl.plan_excludes_csv = ui__ui_key_edit(ctl.plan_excludes_csv, kc, ch);
  }
  if (!__matched && (__m == ben::String("plan_sched_time"))) {
    __matched = true;
    ctl.plan_sched_time = ui__ui_key_edit(ctl.plan_sched_time, kc, ch);
  }
  if (!__matched && (__m == ben::String("btrfs_name"))) {
    __matched = true;
    ctl.btrfs_name = ui__ui_key_edit(ctl.btrfs_name, kc, ch);
  }
  if (!__matched && (__m == ben::String("btrfs_source"))) {
    __matched = true;
    ctl.btrfs_source = ui__ui_key_edit(ctl.btrfs_source, kc, ch);
  }
  if (!__matched && (__m == ben::String("btrfs_dest"))) {
    __matched = true;
    ctl.btrfs_dest = ui__ui_key_edit(ctl.btrfs_dest, kc, ch);
  }
  if (!__matched && (__m == ben::String("set_restic_bin"))) {
    __matched = true;
    ctl.set_restic_bin = ui__ui_key_edit(ctl.set_restic_bin, kc, ch);
  }
  if (!__matched && (__m == ben::String("set_rclone_bin"))) {
    __matched = true;
    ctl.set_rclone_bin = ui__ui_key_edit(ctl.set_rclone_bin, kc, ch);
  }
  if (!__matched && (__m == ben::String("console_cmd"))) {
    __matched = true;
    ctl.console_cmd = ui__ui_key_edit(ctl.console_cmd, kc, ch);
  }
  if (!__matched && (__m == ben::String("browser_target"))) {
    __matched = true;
    ctl.browser_target = ui__ui_key_edit(ctl.browser_target, kc, ch);
  }
  if (!__matched) {
    __matched = true;
    ben::Unit{};
  }
  }
}

