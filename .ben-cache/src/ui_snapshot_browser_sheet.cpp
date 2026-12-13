#include "ben_common.hpp"

El ui_snapshot_browser_sheet__qml_cairn_snapshot_browser_sheet(const CairnController& ctl, int64_t win_w, int64_t win_h, const CairnTheme& th) {
  BEN_TRACE_FN("ui_snapshot_browser_sheet__qml_cairn_snapshot_browser_sheet", "src/ui_snapshot_browser_sheet.ben", 8);
  BEN_TRACE_LINE(9);
  ben::Array<El> rows;
  BEN_TRACE_LINE(10);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(11);
  while (((i < __ben_field_or_len(ctl.browser_nodes)) && (i < static_cast<int64_t>(10LL)))) {
    auto nd = ctl.browser_nodes[i];
    auto ico = ben::String("document-save|document-open-recent");
    if ((nd.kind == ben::String("dir"))) {
      ico = ben::String("document-open-folder-symbolic|folder-sync");
    }
    auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
    auto has_bg = false;
    if ((ctl.browser_selected == nd.path)) {
      bg = ui__rgba(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(55LL));
      has_bg = true;
    }
    rows.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(4LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(6LL), has_bg, bg, (ben::String("browsenode:") + ben::to_str(nd.path)), ben::make_arr_or_tup(ui__Icon(ico, static_cast<int64_t>(16LL), static_cast<int64_t>(16LL), th.accent, ben::String("")), ui__Label(nd.name, static_cast<int64_t>(12LL), (nd.kind == ben::String("dir")), false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(core_util__human_bytes(nd.size), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(74LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg_muted, ben::String("")))));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(28);
  if (rows.empty()) {
    rows.push_back(ui__Label(ben::String("No entries loaded (or snapshot is empty)."), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(40LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_muted, ben::String("")));
  }
  BEN_TRACE_LINE(31);
  auto short_snap = ctl.browser_snap_id;
  BEN_TRACE_LINE(32);
  if ((__ben_field_or_len(short_snap) > static_cast<int64_t>(8LL))) {
    short_snap = ben::ben_slice(short_snap, static_cast<int64_t>(0LL), static_cast<int64_t>(8LL));
  }
  BEN_TRACE_LINE(35);
  return ui_modal__modal_sheet(win_w, win_h, static_cast<int64_t>(620LL), th, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Browse & Restore  ·  ") + ben::to_str(short_snap)), static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui_modal__sheet_close_btn(th))), ui__Label((ben::String("Path: ") + ben::to_str(ctl.browser_path) + ben::String("  (selected: ") + ben::to_str(ctl.browser_selected) + ben::String(")")), static_cast<int64_t>(12LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Group(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(10LL), th.bg, th.card_border, rows), ui__Label(ben::String("Restore Target Directory"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__TextField(ctl.browser_target, ben::String("/tmp/cairn-restore"), (ctl.focused_field == ben::String("browser_target")), static_cast<int64_t>(580LL), ben::String("focus:browser_target"), ben::String(""), static_cast<int64_t>(0LL)), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Cancel"), static_cast<int64_t>(86LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("sheet:close")), ui__Button(ben::String("Restore Selected"), static_cast<int64_t>(136LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("browser:restore"))))));
}

