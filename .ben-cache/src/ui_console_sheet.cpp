#include "ben_common.hpp"

El ui_console_sheet__qml_cairn_console_sheet(const CairnController& ctl, int64_t win_w, int64_t win_h, const CairnTheme& th) {
  BEN_TRACE_FN("ui_console_sheet__qml_cairn_console_sheet", "src/ui_console_sheet.ben", 7);
  BEN_TRACE_LINE(8);
  auto out_txt = ctl.console_output;
  BEN_TRACE_LINE(9);
  if (out_txt.empty()) {
    out_txt = ben::String("Enter restic arguments (e.g. snapshots, stats, check --read-data-subset=5%) and click Run.");
  }
  BEN_TRACE_LINE(11);
  if ((__ben_field_or_len(out_txt) > static_cast<int64_t>(900LL))) {
    out_txt = (ben::ben_slice(out_txt, static_cast<int64_t>(0LL), static_cast<int64_t>(900LL)) + ben::String("…"));
  }
  BEN_TRACE_LINE(14);
  return ui_modal__modal_sheet(win_w, win_h, static_cast<int64_t>(600LL), th, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Restic Console  ·  ") + ben::to_str(ctl.console_repo_id)), static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui_modal__sheet_close_btn(th))), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__TextField(ctl.console_cmd, ben::String("snapshots"), (ctl.focused_field == ben::String("console_cmd")), static_cast<int64_t>(468LL), ben::String("focus:console_cmd"), ben::String(""), static_cast<int64_t>(0LL)), ui__Button(ben::String("Run"), static_cast<int64_t>(82LL), static_cast<int64_t>(30LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("console:run")))), ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.bg, th.card_border, ben::String(""), [&]() { auto _v0 = ui__WrapLabel(out_txt, static_cast<int64_t>(11LL), false, th.fg); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Close"), static_cast<int64_t>(86LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("sheet:close"))))));
}

