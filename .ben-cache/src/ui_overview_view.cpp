#include "ben_common.hpp"

El ui_overview_view___kpi_card(const ben::String& title, const ben::String& value, const ben::String& sub, const Color& val_col, const CairnTheme& th) {
  BEN_TRACE_FN("ui_overview_view___kpi_card", "src/ui_overview_view.ben", 9);
  BEN_TRACE_LINE(10);
  return ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(76LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Label(title, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label(value, static_cast<int64_t>(19LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), val_col, ben::String("")), ui__Label(sub, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_dim, ben::String(""))));
}

ben::String ui_overview_view___repo_name(const CairnController& ctl, const ben::String& rid) {
  BEN_TRACE_FN("ui_overview_view___repo_name", "src/ui_overview_view.ben", 16);
  BEN_TRACE_LINE(17);
  auto ro = core_config__find_repo(ctl.cfg, rid);
  BEN_TRACE_LINE(18);
  if (ro.is_some()) {
    return ro.unwrap().name;
  }
  BEN_TRACE_LINE(20);
  return rid;
}

ben::String ui_overview_view___plan_name(const CairnController& ctl, const ben::String& pid) {
  BEN_TRACE_FN("ui_overview_view___plan_name", "src/ui_overview_view.ben", 22);
  BEN_TRACE_LINE(23);
  auto po = core_config__find_plan(ctl.cfg, pid);
  BEN_TRACE_LINE(24);
  if (po.is_some()) {
    return po.unwrap().name;
  }
  BEN_TRACE_LINE(26);
  return pid;
}

El ui_overview_view__qml_cairn_overview(const CairnController& ctl, int64_t scroll_y, const CairnTheme& th) {
  BEN_TRACE_FN("ui_overview_view__qml_cairn_overview", "src/ui_overview_view.ben", 28);
  BEN_TRACE_LINE(29);
  if (ctl.cfg.repos.empty()) {
    return ui__Scroll(scroll_y, static_cast<int64_t>(32LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), [&]() { auto _v0 = ui__Card(static_cast<int64_t>(28LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Icon(ben::String("folder-cloud|drive-harddisk"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), th.accent, ben::String("")), ui__Label(ben::String("Welcome to Cairn"), static_cast<int64_t>(20LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))), ui__WrapLabel(ben::String("Connect a repository (Hearth Cloud Drive / rclone, local folder, S3, Backblaze B2, or SFTP) and create your first scheduled backup plan or Btrfs snapshot plan."), static_cast<int64_t>(13LL), false, th.fg_muted), ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String("Add Repository…"), static_cast<int64_t>(148LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:add_repo")), ui__Button(ben::String("Add Btrfs Plan…"), static_cast<int64_t>(140LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, th.card_border, true, th.fg, ben::String("action:new_btrfs")))))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  }
  BEN_TRACE_LINE(44);
  int64_t active_timers = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(45);
  { auto __ben_iter = ctl.timers;
  for (const auto& t : __ben_iter) {
    if (t.enabled) {
      active_timers += static_cast<int64_t>(1LL);
    }
  } }
  BEN_TRACE_LINE(49);
  int64_t err_cnt = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(50);
  int64_t ei = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(51);
  while (((ei < __ben_field_or_len(ctl.operations)) && (ei < static_cast<int64_t>(20LL)))) {
    if ((ben::RsValue::field_or_status(ctl.operations[ei]) == ben::String("error"))) {
      err_cnt += static_cast<int64_t>(1LL);
    }
    ei += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(56);
  auto r_word = ben::String("repositories");
  BEN_TRACE_LINE(57);
  if ((__ben_field_or_len(ctl.cfg.repos) == static_cast<int64_t>(1LL))) {
    r_word = ben::String("repository");
  }
  BEN_TRACE_LINE(59);
  auto p_word = ben::String("plans");
  BEN_TRACE_LINE(60);
  if ((__ben_field_or_len(ctl.cfg.plans) == static_cast<int64_t>(1LL))) {
    p_word = ben::String("plan");
  }
  BEN_TRACE_LINE(62);
  auto t_word = ben::String("scheduled timers");
  BEN_TRACE_LINE(63);
  if ((active_timers == static_cast<int64_t>(1LL))) {
    t_word = ben::String("scheduled timer");
  }
  BEN_TRACE_LINE(65);
  auto sub_line = (ben::to_str(__ben_field_or_len(ctl.cfg.repos)) + ben::String(" ") + ben::to_str(r_word) + ben::String("  ·  ") + ben::to_str(__ben_field_or_len(ctl.cfg.plans)) + ben::String(" ") + ben::to_str(p_word) + ben::String("  ·  ") + ben::to_str(active_timers) + ben::String(" ") + ben::to_str(t_word));
  BEN_TRACE_LINE(67);
  ben::Array<El> items;
  BEN_TRACE_LINE(70);
  items.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(48LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Overview"), static_cast<int64_t>(22LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(sub_line, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(ben::String("Add Repository…"), static_cast<int64_t>(140LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("action:add_repo")), ui__Button(ben::String("New Plan…"), static_cast<int64_t>(106LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:new_plan")))));
  BEN_TRACE_LINE(80);
  if ((!ctl.live_ops.empty())) {
    items.push_back(ui__Label(ben::String("Running Now"), static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")));
    { auto __ben_iter = ctl.live_ops;
    for (const auto& lop : __ben_iter) {
      auto tgt = lop.repo_id;
      if ((!lop.plan_id.empty())) {
        tgt = ui_overview_view___plan_name(ctl, lop.plan_id);
      }
      items.push_back(ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, th.accent, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::to_str(lop.kind) + ben::String("  ·  ") + ben::to_str(tgt)), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label((ben::to_str(lop.percent_done) + ben::String("%")), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(44LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg_muted, ben::String("")))), ui__Progress(lop.percent_done, static_cast<int64_t>(6LL)), ui__Label((ben::to_str(lop.phase) + ben::String("  ·  ") + ben::to_str(lop.files_done) + ben::String("/") + ben::to_str(lop.total_files) + ben::String(" files  ·  ") + ben::to_str(core_util__human_bytes(lop.bytes_done))), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))));
    } }
  }
  BEN_TRACE_LINE(96);
  auto st_val = ben::String("Healthy");
  BEN_TRACE_LINE(97);
  auto st_sub = ben::String("All recent backups OK");
  BEN_TRACE_LINE(98);
  auto st_col = th.green;
  BEN_TRACE_LINE(99);
  if ((err_cnt > static_cast<int64_t>(0LL))) {
    st_val = (ben::to_str(err_cnt) + ben::String(" Issue(s)"));
    st_sub = ben::String("Check Activity log");
    st_col = th.danger;
  }
  BEN_TRACE_LINE(104);
  auto cloud_n = (__ben_field_or_len(ctl.rclone.remotes) + __ben_field_or_len(core_rclone__list_hearth_google_accounts()));
  BEN_TRACE_LINE(105);
  items.push_back(ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(0LL), static_cast<int64_t>(76LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui_overview_view___kpi_card(ben::String("Total Stored"), ctl.stats.total_stored, (ben::to_str(ctl.stats.snapshot_count) + ben::String(" snapshots")), th.fg, th), ui_overview_view___kpi_card(ben::String("Backup Plans"), ben::to_str(__ben_field_or_len(ctl.cfg.plans)), (ben::to_str(active_timers) + ben::String(" scheduled")), th.fg, th), ui_overview_view___kpi_card(ben::String("Repositories"), ben::to_str(__ben_field_or_len(ctl.cfg.repos)), (ben::to_str(cloud_n) + ben::String(" cloud drives")), th.fg, th), ui_overview_view___kpi_card(ben::String("Status"), st_val, st_sub, st_col, th))));
  BEN_TRACE_LINE(113);
  items.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Backup Plans"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("@icon:refresh"), static_cast<int64_t>(24LL), static_cast<int64_t>(22LL), static_cast<int64_t>(3LL), static_cast<int64_t>(11LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), true, th.fg_muted, ben::String("action:sync_timers")), ui__Label(ben::String("Sync Timers"), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(82LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg, ben::String("action:sync_timers")))));
  BEN_TRACE_LINE(119);
  if (ctl.cfg.plans.empty()) {
    items.push_back(ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("No backup plans yet. Create a plan to choose folders and schedules."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Button(ben::String("Create Plan…"), static_cast<int64_t>(116LL), static_cast<int64_t>(30LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:new_plan")))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  } else {
    { auto __ben_iter = ctl.cfg.plans;
    for (const auto& pl : __ben_iter) {
      auto dot = th.fg_dim;
      auto last_txt = ben::String("Never run");
      { auto __ben_iter = ctl.operations;
      for (const auto& op : __ben_iter) {
        if (((op.plan_id == pl.id) && (op.kind == ben::String("backup")))) {
          dot = ui_theme__status_color(th, ben::RsValue::field_or_status(op));
          last_txt = (ben::String("Last: ") + ben::to_str(core_util__fmt_rel_ms(op.started_at)) + ben::String(" (") + ben::to_str(ben::RsValue::field_or_status(op)) + ben::String(")"));
          break;
        }
      } }
      auto sched_txt = core_config__schedule_human_summary(pl.schedule);
      auto meta = (ben::to_str(sched_txt) + ben::String("  ·  ") + ben::to_str(last_txt));
      auto rname = ui_overview_view___repo_name(ctl, pl.repo_id);
      items.push_back(ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, (ben::String("nav:plan:") + ben::to_str(pl.id)), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(0LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(5LL), true, dot, ben::String(""), {}), ui__Column(static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label((ben::to_str(pl.name) + ben::String("  →  ") + ben::to_str(rname)), static_cast<int64_t>(14LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(meta, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(ben::String("Back Up Now"), static_cast<int64_t>(118LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("backup:") + ben::to_str(pl.id))))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
    } }
  }
  BEN_TRACE_LINE(150);
  items.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Recent Activity"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(ben::String("View All"), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(64LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg, ben::String("nav:activity")))));
  BEN_TRACE_LINE(155);
  ben::Array<El> act_rows;
  BEN_TRACE_LINE(156);
  int64_t ai = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(157);
  while (((ai < __ben_field_or_len(ctl.operations)) && (ai < static_cast<int64_t>(8LL)))) {
    auto op = ctl.operations[ai];
    auto tgt = ui_overview_view___repo_name(ctl, op.repo_id);
    if ((!op.plan_id.empty())) {
      tgt = ui_overview_view___plan_name(ctl, op.plan_id);
    }
    auto desc = tgt;
    if ((!op.error_message.empty())) {
      desc = (ben::to_str(tgt) + ben::String("  ·  ") + ben::to_str(op.error_message));
    } else {
      if ((op.bytes_added > static_cast<int64_t>(0LL))) {
        desc = (ben::to_str(tgt) + ben::String("  ·  +") + ben::to_str(core_util__human_bytes(op.bytes_added)));
      }
    }
    auto dot_c = ui_theme__status_color(th, ben::RsValue::field_or_status(op));
    auto kind_lbl = op.kind;
    if ((!kind_lbl.empty())) {
      auto b0 = ben::str_byte_at(kind_lbl, static_cast<int64_t>(0LL));
      if (((b0 >= static_cast<int64_t>(97LL)) && (b0 <= static_cast<int64_t>(122LL)))) {
        kind_lbl = (ben::to_str(ben::str_from_byte((b0 - static_cast<int64_t>(32LL)))) + ben::to_str(ben::ben_slice(kind_lbl, static_cast<int64_t>(1LL), static_cast<int64_t>(kind_lbl.size()))));
      }
    }
    act_rows.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, (ben::String("oplog:") + ben::to_str(op.id)), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), true, dot_c, ben::String(""), {}), ui__Label(kind_lbl, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(68LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(desc, static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(core_util__fmt_rel_ms(op.started_at), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(70LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg_muted, ben::String("")))));
    ai += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(181);
  if (act_rows.empty()) {
    act_rows.push_back(ui__Label(ben::String("No operations recorded yet."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")));
  }
  BEN_TRACE_LINE(184);
  items.push_back(ui__Group(static_cast<int64_t>(14LL), static_cast<int64_t>(8LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, act_rows));
  BEN_TRACE_LINE(186);
  return ui__Scroll(scroll_y, static_cast<int64_t>(24LL), static_cast<int64_t>(16LL), static_cast<int64_t>(1LL), items);
}

