#include "ben_common.hpp"

El ui_app_menu___mitem(const ben::String& label, const ben::String& act, bool checked, const CairnTheme& th) {
  BEN_TRACE_FN("ui_app_menu___mitem", "src/ui_app_menu.ben", 6);
  BEN_TRACE_LINE(7);
  auto chk = ben::String("");
  BEN_TRACE_LINE(8);
  if (checked) {
    chk = ben::String("✓");
  }
  BEN_TRACE_LINE(10);
  return ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(8LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, act, ben::make_arr_or_tup(ui__Label(chk, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(14LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.accent, ben::String("")), ui__Label(label, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String(""))));
}

El ui_app_menu__qml_cairn_app_menu(const CairnController& ctl, int64_t win_w, const CairnTheme& th) {
  BEN_TRACE_FN("ui_app_menu__qml_cairn_app_menu", "src/ui_app_menu.ben", 15);
  BEN_TRACE_LINE(16);
  int64_t mw = static_cast<int64_t>(236LL);
  BEN_TRACE_LINE(17);
  auto mx = ((win_w - mw) - static_cast<int64_t>(14LL));
  BEN_TRACE_LINE(18);
  int64_t my = static_cast<int64_t>(50LL);
  BEN_TRACE_LINE(19);
  auto glass_bg = ui__rgba(static_cast<int64_t>(30LL), static_cast<int64_t>(32LL), static_cast<int64_t>(38LL), static_cast<int64_t>(244LL));
  BEN_TRACE_LINE(20);
  if ((!th.dark)) {
    glass_bg = ui__rgba(static_cast<int64_t>(246LL), static_cast<int64_t>(246LL), static_cast<int64_t>(250LL), static_cast<int64_t>(244LL));
  }
  BEN_TRACE_LINE(23);
  ben::Array<El> kids = ben::make_arr_or_tup(ui_app_menu___mitem(ben::String("Add Repository…"), ben::String("action:add_repo"), false, th), ui_app_menu___mitem(ben::String("New Backup Plan…"), ben::String("action:new_plan"), false, th), ui_app_menu___mitem(ben::String("New Btrfs Plan…"), ben::String("action:new_btrfs"), false, th), ui__Divider(), ui_app_menu___mitem(ben::String("Refresh Status"), ben::String("action:refresh"), false, th), ui_app_menu___mitem(ben::String("Sync Timers"), ben::String("action:sync_timers"), false, th), ui__Divider(), ui_app_menu___mitem(ben::String("Overview"), ben::String("nav:overview"), (ctl.active_page == ben::String("overview")), th), ui_app_menu___mitem(ben::String("Activity"), ben::String("nav:activity"), (ctl.active_page == ben::String("activity")), th), ui_app_menu___mitem(ben::String("Schedules"), ben::String("nav:schedules"), (ctl.active_page == ben::String("schedules")), th), ui_app_menu___mitem(ben::String("Show Sidebar"), ben::String("sidebar:toggle"), ctl.sidebar_open, th), ui__Divider(), ui_app_menu___mitem(ben::String("Settings…"), ben::String("action:settings"), false, th), ui_app_menu___mitem(ben::String("Cairn Help"), ben::String("action:help"), false, th), ui_app_menu___mitem(ben::String("Keyboard Shortcuts"), ben::String("action:shortcuts"), false, th), ui_app_menu___mitem(ben::String("About Cairn"), ben::String("action:about"), false, th), ui__Divider(), ui_app_menu___mitem(ben::String("Quit Cairn"), ben::String("window:close"), false, th));
  BEN_TRACE_LINE(44);
  return ui__Popup(mx, my, mw, ben::String("menu:close"), [&]() { auto _v0 = ui__Card(static_cast<int64_t>(6LL), static_cast<int64_t>(2LL), mw, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), glass_bg, th.glass_rim, ben::String("focus:keep"), kids); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

