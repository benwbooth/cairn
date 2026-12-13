#include "ben_common.hpp"

El ui_op_log_sheet__qml_cairn_op_log_sheet(const CairnController& ctl, int64_t win_w, int64_t win_h, const CairnTheme& th) {
  BEN_TRACE_FN("ui_op_log_sheet__qml_cairn_op_log_sheet", "src/ui_op_log_sheet.ben", 8);
  BEN_TRACE_LINE(9);
  auto op = ctl.oplog_op;
  BEN_TRACE_LINE(10);
  auto body_txt = op.log_text;
  BEN_TRACE_LINE(11);
  if (body_txt.empty()) {
    body_txt = op.error_message;
  }
  BEN_TRACE_LINE(13);
  if (body_txt.empty()) {
    body_txt = ben::String("No detailed output recorded for this operation.");
  }
  BEN_TRACE_LINE(15);
  if ((__ben_field_or_len(body_txt) > static_cast<int64_t>(900LL))) {
    body_txt = (ben::ben_slice(body_txt, static_cast<int64_t>(0LL), static_cast<int64_t>(900LL)) + ben::String("…"));
  }
  BEN_TRACE_LINE(18);
  auto st_col = ui_theme__status_color(th, ben::RsValue::field_or_status(op));
  BEN_TRACE_LINE(20);
  return ui_modal__modal_sheet(win_w, win_h, static_cast<int64_t>(580LL), th, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Operation #") + ben::to_str(op.id) + ben::String("  ·  ") + ben::to_str(op.kind)), static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::RsValue::field_or_status(op), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(8LL), static_cast<int64_t>(11LL), static_cast<int64_t>(11LL), true, false, false, true, ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(20LL)), true, st_col, ben::String("")), ui_modal__sheet_close_btn(th))), ui__Label((ben::String("Repo: ") + ben::to_str(op.repo_id) + ben::String("  ·  Trigger: ") + ben::to_str(op.trigger) + ben::String("  ·  Duration: ") + ben::to_str(core_util__fmt_duration(op.started_at, op.finished_at))), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label((ben::String("Files: ") + ben::to_str(op.files_new) + ben::String(" new, ") + ben::to_str(op.files_changed) + ben::String(" changed  ·  Added: ") + ben::to_str(core_util__human_bytes(op.bytes_added))), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.bg, th.card_border, ben::String(""), [&]() { auto _v0 = ui__WrapLabel(body_txt, static_cast<int64_t>(11LL), false, th.fg); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Close"), static_cast<int64_t>(86LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("sheet:close"))))));
}

