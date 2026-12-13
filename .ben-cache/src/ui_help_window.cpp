#include "ben_common.hpp"

El ui_help_window___htab(const ben::String& label, int64_t idx, bool active, const CairnTheme& th) {
  BEN_TRACE_FN("ui_help_window___htab", "src/ui_help_window.ben", 7);
  BEN_TRACE_LINE(8);
  auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(9);
  auto fg = th.fg_muted;
  BEN_TRACE_LINE(10);
  if (active) {
    bg = th.accent;
    fg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(13);
  return ui__Button(label, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(12LL), static_cast<int64_t>(13LL), static_cast<int64_t>(12LL), active, false, true, true, bg, true, fg, (ben::String("helptab:") + ben::to_str(idx)));
}

El ui_help_window__qml_cairn_help_window(const CairnController& ctl, int64_t win_w, int64_t win_h, const CairnTheme& th) {
  BEN_TRACE_FN("ui_help_window__qml_cairn_help_window", "src/ui_help_window.ben", 15);
  BEN_TRACE_LINE(16);
  ben::Array<El> body;
  BEN_TRACE_LINE(17);
  if ((ctl.help_tab == static_cast<int64_t>(0LL))) {
    body = ben::make_arr_or_tup(ui__Label(ben::String("How Cairn Works"), static_cast<int64_t>(14LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__WrapLabel(ben::String("1. Add a Repository (Hearth Cloud Drive / rclone, local folder, S3, Backblaze B2, or SFTP).\n2. Create a Backup Plan choosing folders, exclusions, schedule, and GFS retention.\n3. Sync Timers to let systemd --user run scheduled backups with zero idle memory.\n4. Browse & restore individual files or full snapshots anytime."), static_cast<int64_t>(12LL), false, th.fg_muted));
  } else {
    body = ben::make_arr_or_tup(ui__Label(ben::String("Keyboard Shortcuts"), static_cast<int64_t>(14LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Ctrl+1 / 2 / 3"), static_cast<int64_t>(12LL), false, true, static_cast<int64_t>(140LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.accent, ben::String("")), ui__Label(ben::String("Switch Overview / Activity / Schedules"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Ctrl+Shift+R / Ctrl+N"), static_cast<int64_t>(12LL), false, true, static_cast<int64_t>(140LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.accent, ben::String("")), ui__Label(ben::String("Add Repository / New Backup Plan"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("F5 / Ctrl+R"), static_cast<int64_t>(12LL), false, true, static_cast<int64_t>(140LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.accent, ben::String("")), ui__Label(ben::String("Refresh status & timers"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Ctrl+, / Esc"), static_cast<int64_t>(12LL), false, true, static_cast<int64_t>(140LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.accent, ben::String("")), ui__Label(ben::String("Open Settings / Close Sheet or Menu"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))));
  }
  BEN_TRACE_LINE(43);
  ben::Array<El> kids = ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Cairn Help"), static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui_modal__sheet_close_btn(th))), ui__Row(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(2LL), static_cast<int64_t>(2LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(15LL), true, th.bg, ben::String(""), ben::make_arr_or_tup(ui_help_window___htab(ben::String("Guide"), static_cast<int64_t>(0LL), (ctl.help_tab == static_cast<int64_t>(0LL)), th), ui_help_window___htab(ben::String("Shortcuts"), static_cast<int64_t>(1LL), (ctl.help_tab == static_cast<int64_t>(1LL)), th))), ui__Spacer(static_cast<int64_t>(1LL)))));
  BEN_TRACE_LINE(56);
  { auto __ben_iter = body;
  for (const auto& b : __ben_iter) {
    kids.push_back(b);
  } }
  BEN_TRACE_LINE(58);
  kids.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Close"), static_cast<int64_t>(86LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("sheet:close")))));
  BEN_TRACE_LINE(63);
  return ui_modal__modal_sheet(win_w, win_h, static_cast<int64_t>(520LL), th, kids);
}

