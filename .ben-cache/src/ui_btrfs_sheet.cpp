#include "ben_common.hpp"

El ui_btrfs_sheet___bs_pill(const ben::String& label, const ben::String& k, const ben::String& cur, const CairnTheme& th) {
  BEN_TRACE_FN("ui_btrfs_sheet___bs_pill", "src/ui_btrfs_sheet.ben", 7);
  BEN_TRACE_LINE(8);
  auto bg = ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL));
  BEN_TRACE_LINE(9);
  auto fg = th.fg;
  BEN_TRACE_LINE(10);
  if ((cur == k)) {
    bg = th.accent;
    fg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(13);
  return ui__Button(label, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(12LL), (cur == k), false, true, true, bg, true, fg, (ben::String("btrfsform:sched:") + ben::to_str(k)));
}

El ui_btrfs_sheet__qml_cairn_btrfs_sheet(const CairnController& ctl, int64_t win_w, int64_t win_h, const CairnTheme& th) {
  BEN_TRACE_FN("ui_btrfs_sheet__qml_cairn_btrfs_sheet", "src/ui_btrfs_sheet.ben", 15);
  BEN_TRACE_LINE(16);
  auto title = ben::String("New Btrfs Snapshot Plan");
  BEN_TRACE_LINE(17);
  if ((!ctl.btrfs_edit_id.empty())) {
    title = ben::String("Edit Btrfs Plan");
  }
  BEN_TRACE_LINE(20);
  return ui_modal__modal_sheet(win_w, win_h, static_cast<int64_t>(500LL), th, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(title, static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui_modal__sheet_close_btn(th))), ui__Label(ben::String("Plan Name"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__TextField(ctl.btrfs_name, ben::String("Home Snapshots"), (ctl.focused_field == ben::String("btrfs_name")), static_cast<int64_t>(460LL), ben::String("focus:btrfs_name"), ben::String(""), static_cast<int64_t>(0LL)), ui__Label(ben::String("Source Subvolume"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__TextField(ctl.btrfs_source, ben::String("/home"), (ctl.focused_field == ben::String("btrfs_source")), static_cast<int64_t>(460LL), ben::String("focus:btrfs_source"), ben::String(""), static_cast<int64_t>(0LL)), ui__Label(ben::String("Snapshot Directory"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__TextField(ctl.btrfs_dest, ben::String("/home/.snapshots"), (ctl.focused_field == ben::String("btrfs_dest")), static_cast<int64_t>(460LL), ben::String("focus:btrfs_dest"), ben::String(""), static_cast<int64_t>(0LL)), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui_btrfs_sheet___bs_pill(ben::String("Hourly"), ben::String("hourly"), ctl.btrfs_sched, th), ui_btrfs_sheet___bs_pill(ben::String("Daily"), ben::String("daily"), ctl.btrfs_sched, th), ui_btrfs_sheet___bs_pill(ben::String("Manual"), ben::String("manual"), ctl.btrfs_sched, th))), ui__Row(static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Checkbox(ben::String("Read-only snapshots (-r)"), ctl.btrfs_ro, static_cast<int64_t>(0LL), ben::String("btrfsform:ro")), ui__Checkbox(ben::String("Use pkexec if needed"), ctl.btrfs_pkexec, static_cast<int64_t>(0LL), ben::String("btrfsform:pkexec")))), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Cancel"), static_cast<int64_t>(86LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("sheet:close")), ui__Button(ben::String("Save Btrfs Plan"), static_cast<int64_t>(136LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("btrfsform:save"))))));
}

