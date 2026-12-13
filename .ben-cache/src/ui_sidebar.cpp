#include "ben_common.hpp"

El ui_sidebar___nav_row(const ben::String& icon, const ben::String& label, bool active, const Color& dot_col, bool has_dot, const ben::String& badge, bool alert, const ben::String& act, const CairnTheme& th) {
  BEN_TRACE_FN("ui_sidebar___nav_row", "src/ui_sidebar.ben", 8);
  BEN_TRACE_LINE(9);
  auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(10);
  auto has_bg = false;
  BEN_TRACE_LINE(11);
  auto fg = th.fg;
  BEN_TRACE_LINE(12);
  auto ico_fg = th.fg_muted;
  BEN_TRACE_LINE(13);
  if (active) {
    bg = th.accent;
    has_bg = true;
    fg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
    ico_fg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(19);
  ben::Array<El> kids = ben::make_arr_or_tup(ui__Icon(icon, static_cast<int64_t>(16LL), static_cast<int64_t>(16LL), ico_fg, ben::String("")), ui__Label(label, static_cast<int64_t>(13LL), active, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, ben::String("")));
  BEN_TRACE_LINE(23);
  if (has_dot) {
    auto dc = dot_col;
    if (active) {
      dc = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
    }
    kids.push_back(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), true, dc, ben::String(""), {}));
  }
  BEN_TRACE_LINE(28);
  if ((!badge.empty())) {
    auto bbg = ui__rgb(static_cast<int64_t>(66LL), static_cast<int64_t>(68LL), static_cast<int64_t>(74LL));
    auto bfg = ui__rgb(static_cast<int64_t>(210LL), static_cast<int64_t>(212LL), static_cast<int64_t>(218LL));
    if (alert) {
      bbg = th.danger;
      bfg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
    } else {
      if (active) {
        bbg = ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(64LL));
        bfg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
      }
    }
    kids.push_back(ui__Button(badge, static_cast<int64_t>(24LL), static_cast<int64_t>(18LL), static_cast<int64_t>(4LL), static_cast<int64_t>(9LL), static_cast<int64_t>(11LL), true, false, true, true, bbg, true, bfg, act));
  }
  BEN_TRACE_LINE(38);
  return ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), has_bg, bg, act, kids);
}

El ui_sidebar___section_hdr(const ben::String& title, const ben::String& add_action, const CairnTheme& th) {
  BEN_TRACE_FN("ui_sidebar___section_hdr", "src/ui_sidebar.ben", 40);
  BEN_TRACE_LINE(41);
  ben::Array<El> kids = [&]() { auto _v0 = ui__Label(title, static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(44);
  if ((!add_action.empty())) {
    kids.push_back(ui__Button(ben::String("+"), static_cast<int64_t>(22LL), static_cast<int64_t>(20LL), static_cast<int64_t>(2LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), true, false, true, true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), true, th.fg_muted, add_action));
  }
  BEN_TRACE_LINE(46);
  return ui__Row(static_cast<int64_t>(4LL), static_cast<int64_t>(6LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), kids);
}

El ui_sidebar___cairn_brand(const CairnTheme& th) {
  BEN_TRACE_FN("ui_sidebar___cairn_brand", "src/ui_sidebar.ben", 48);
  BEN_TRACE_LINE(49);
  auto stone_light = ui__rgb(static_cast<int64_t>(215LL), static_cast<int64_t>(232LL), static_cast<int64_t>(252LL));
  BEN_TRACE_LINE(50);
  auto stone_mid = ui__rgb(static_cast<int64_t>(165LL), static_cast<int64_t>(204LL), static_cast<int64_t>(245LL));
  BEN_TRACE_LINE(51);
  auto brand_ico = ui__Column(static_cast<int64_t>(1LL), static_cast<int64_t>(3LL), static_cast<int64_t>(22LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), true, ui__rgb(static_cast<int64_t>(38LL), static_cast<int64_t>(66LL), static_cast<int64_t>(99LL)), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, stone_light, ben::String(""), {}), ui__Spacer(static_cast<int64_t>(1LL)))), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(3LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, stone_mid, ben::String(""), {}), ui__Spacer(static_cast<int64_t>(1LL)))), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(3LL), static_cast<int64_t>(13LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, stone_light, ben::String(""), {}), ui__Spacer(static_cast<int64_t>(1LL)))), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), true, stone_mid, ben::String(""), {}), ui__Spacer(static_cast<int64_t>(1LL))))));
  BEN_TRACE_LINE(73);
  return ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(12LL), static_cast<int64_t>(46LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ben::move(brand_ico), ui__Label(ben::String("Cairn"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("@icon:sidebar"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), static_cast<int64_t>(4LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), true, th.fg_muted, ben::String("sidebar:toggle"))));
}

El ui_sidebar__qml_cairn_sidebar(const CairnController& ctl, const CairnTheme& th) {
  BEN_TRACE_FN("ui_sidebar__qml_cairn_sidebar", "src/ui_sidebar.ben", 79);
  BEN_TRACE_LINE(80);
  int64_t active_timers = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(81);
  { auto __ben_iter = ctl.timers;
  for (const auto& t : __ben_iter) {
    if (t.enabled) {
      active_timers += static_cast<int64_t>(1LL);
    }
  } }
  BEN_TRACE_LINE(84);
  auto timer_badge = ben::String("");
  BEN_TRACE_LINE(85);
  if ((active_timers > static_cast<int64_t>(0LL))) {
    timer_badge = ben::to_str(active_timers);
  }
  BEN_TRACE_LINE(88);
  int64_t err_cnt = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(89);
  int64_t ei = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(90);
  while (((ei < __ben_field_or_len(ctl.operations)) && (ei < static_cast<int64_t>(20LL)))) {
    if ((ben::RsValue::field_or_status(ctl.operations[ei]) == ben::String("error"))) {
      err_cnt += static_cast<int64_t>(1LL);
    }
    ei += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(94);
  auto err_badge = ben::String("");
  BEN_TRACE_LINE(95);
  if ((err_cnt > static_cast<int64_t>(0LL))) {
    err_badge = ben::to_str(err_cnt);
  }
  BEN_TRACE_LINE(98);
  auto live_badge = ben::String("");
  BEN_TRACE_LINE(99);
  if ((!ctl.live_ops.empty())) {
    live_badge = ben::to_str(__ben_field_or_len(ctl.live_ops));
  }
  BEN_TRACE_LINE(102);
  ben::Array<El> col_items = ben::make_arr_or_tup(ui_sidebar___cairn_brand(th), ui_sidebar___section_hdr(ben::String("Cairn"), ben::String(""), th), ui_sidebar___nav_row(ben::String("go-home|view-dashboard|computer"), ben::String("Overview"), (ctl.active_page == ben::String("overview")), th.green, false, live_badge, false, ben::String("nav:overview"), th), ui_sidebar___nav_row(ben::String("view-history|document-open-recent|appointment-soon"), ben::String("Activity"), (ctl.active_page == ben::String("activity")), th.green, false, err_badge, (err_cnt > static_cast<int64_t>(0LL)), ben::String("nav:activity"), th), ui_sidebar___nav_row(ben::String("clock|preferences-system-time|appointment-soon"), ben::String("Schedules"), (ctl.active_page == ben::String("schedules")), th.green, false, timer_badge, false, ben::String("nav:schedules"), th), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), {}), ui_sidebar___section_hdr(ben::String("Backup Plans"), ben::String("action:new_plan"), th));
  BEN_TRACE_LINE(112);
  { auto __ben_iter = ctl.cfg.plans;
  for (const auto& pl : __ben_iter) {
    auto dot = th.fg_dim;
    { auto __ben_iter = ctl.operations;
    for (const auto& op : __ben_iter) {
      if (((op.plan_id == pl.id) && (op.kind == ben::String("backup")))) {
        dot = ui_theme__status_color(th, ben::RsValue::field_or_status(op));
        break;
      }
    } }
    col_items.push_back(ui_sidebar___nav_row(ben::String("document-save|folder-sync|folder"), pl.name, ((ctl.active_page == ben::String("plan")) && (ctl.selected_id == pl.id)), dot, true, ben::String(""), false, (ben::String("nav:plan:") + ben::to_str(pl.id)), th));
  } }
  BEN_TRACE_LINE(120);
  if ((ctl.cfg.plans.empty() && (!ctl.cfg.repos.empty()))) {
    col_items.push_back(ui_sidebar___nav_row(ben::String("list-add"), ben::String("Add Backup Plan…"), false, th.fg_dim, false, ben::String(""), false, ben::String("action:new_plan"), th));
  }
  BEN_TRACE_LINE(123);
  col_items.push_back(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), {}));
  BEN_TRACE_LINE(124);
  col_items.push_back(ui_sidebar___section_hdr(ben::String("Btrfs Snapshots"), ben::String("action:new_btrfs"), th));
  BEN_TRACE_LINE(125);
  { auto __ben_iter = ctl.cfg.btrfs_plans;
  for (const auto& bp : __ben_iter) {
    col_items.push_back(ui_sidebar___nav_row(ben::String("drive-harddisk-symbolic|drive-harddisk"), bp.name, ((ctl.active_page == ben::String("btrfs")) && (ctl.selected_id == bp.id)), th.green, false, ben::String(""), false, (ben::String("nav:btrfs:") + ben::to_str(bp.id)), th));
  } }
  BEN_TRACE_LINE(127);
  if (ctl.cfg.btrfs_plans.empty()) {
    col_items.push_back(ui_sidebar___nav_row(ben::String("list-add"), ben::String("Add Btrfs Plan…"), false, th.fg_dim, false, ben::String(""), false, ben::String("action:new_btrfs"), th));
  }
  BEN_TRACE_LINE(130);
  col_items.push_back(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), {}));
  BEN_TRACE_LINE(131);
  col_items.push_back(ui_sidebar___section_hdr(ben::String("Repositories"), ben::String("action:add_repo"), th));
  BEN_TRACE_LINE(132);
  { auto __ben_iter = ctl.cfg.repos;
  for (const auto& rp : __ben_iter) {
    auto r_ico = ben::String("cloud-upload-symbolic|cloud-download-symbolic|drive-harddisk-symbolic");
    if ((rp.kind == ben::String("local"))) {
      r_ico = ben::String("drive-harddisk-symbolic|drive-harddisk");
    } else {
      if ((rp.kind == ben::String("hearth_google"))) {
        r_ico = ben::String("cloud-download-symbolic|cloud-upload-symbolic");
      }
    }
    col_items.push_back(ui_sidebar___nav_row(r_ico, rp.name, ((ctl.active_page == ben::String("repo")) && (ctl.selected_id == rp.id)), th.green, false, ben::String(""), false, (ben::String("nav:repo:") + ben::to_str(rp.id)), th));
  } }
  BEN_TRACE_LINE(140);
  if (ctl.cfg.repos.empty()) {
    col_items.push_back(ui_sidebar___nav_row(ben::String("list-add"), ben::String("Add Repository…"), false, th.fg_dim, false, ben::String(""), false, ben::String("action:add_repo"), th));
  }
  BEN_TRACE_LINE(143);
  col_items.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(145);
  return ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(8LL), static_cast<int64_t>(258LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.sidebar_bg, col_items);
}

