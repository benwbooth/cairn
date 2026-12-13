#include "ben_common.hpp"

El ui_schedules_view__qml_cairn_schedules(const CairnController& ctl, int64_t scroll_y, const CairnTheme& th) {
  BEN_TRACE_FN("ui_schedules_view__qml_cairn_schedules", "src/ui_schedules_view.ben", 7);
  BEN_TRACE_LINE(8);
  ben::Array<El> items;
  BEN_TRACE_LINE(10);
  items.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(48LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Scheduled Timers"), static_cast<int64_t>(22LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label((ben::String("Managed natively by ") + ben::to_str(core_systemd__scheduler_backend_name()) + ben::String(" — zero idle memory when Cairn is closed.")), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(ben::String("Sync Timers"), static_cast<int64_t>(116LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:sync_timers")))));
  BEN_TRACE_LINE(18);
  ben::Array<El> rows;
  BEN_TRACE_LINE(19);
  { auto __ben_iter = ctl.timers;
  for (const auto& tm : __ben_iter) {
    auto dot_c = th.fg_dim;
    auto pill_bg = th.bg;
    auto pill_fg = th.fg_muted;
    auto pill_txt = ben::String("Manual");
    if (tm.active) {
      dot_c = th.green;
      pill_bg = ui__rgba(static_cast<int64_t>(48LL), static_cast<int64_t>(209LL), static_cast<int64_t>(88LL), static_cast<int64_t>(40LL));
      pill_fg = th.green;
      pill_txt = ben::String("Active");
    } else {
      if (tm.enabled) {
        dot_c = th.warn;
        pill_bg = ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL), static_cast<int64_t>(40LL));
        pill_fg = th.warn;
        pill_txt = ben::String("Pending Sync");
      }
    }
    auto meta = tm.summary;
    if ((!tm.calendar.empty())) {
      meta += (ben::String("  ·  OnCalendar=") + ben::to_str(tm.calendar));
    }
    if ((!tm.next_run.empty())) {
      meta += (ben::String("  ·  Next: ") + ben::to_str(tm.next_run));
    }
    ben::Array<El> r_kids = ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(5LL), true, dot_c, ben::String(""), {}), ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(tm.target_name, static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(tm.unit, static_cast<int64_t>(12LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Label(meta, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(pill_txt, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(8LL), static_cast<int64_t>(11LL), static_cast<int64_t>(11LL), true, false, false, true, pill_bg, true, pill_fg, ben::String("")));
    if (tm.enabled) {
      r_kids.push_back(ui__Button(ben::String("Inspect"), static_cast<int64_t>(78LL), static_cast<int64_t>(28LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("inspect_timer:") + ben::to_str(tm.unit))));
    }
    rows.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(52LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), r_kids));
  } }
  BEN_TRACE_LINE(56);
  if (rows.empty()) {
    rows.push_back(ui__Label(ben::String("No scheduled backup plans or maintenance jobs yet."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(48LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_muted, ben::String("")));
  }
  BEN_TRACE_LINE(59);
  items.push_back(ui__Group(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, rows));
  BEN_TRACE_LINE(61);
  if ((!ctl.inspected_unit_text.empty())) {
    items.push_back(ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Generated timer definition — ") + ben::to_str(ctl.inspected_unit_title)), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("Close"), static_cast<int64_t>(70LL), static_cast<int64_t>(26LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(13LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("inspect_timer_close")))), ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), th.bg, th.card_border, ben::String(""), [&]() { auto _v0 = ui__WrapLabel(ctl.inspected_unit_text, static_cast<int64_t>(11LL), false, th.fg); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()))));
  }
  BEN_TRACE_LINE(72);
  return ui__Scroll(scroll_y, static_cast<int64_t>(24LL), static_cast<int64_t>(16LL), static_cast<int64_t>(1LL), items);
}

