#include "ben_common.hpp"

El ui_plan_view___seg_tab(const ben::String& label, int64_t idx, bool active, const CairnTheme& th) {
  BEN_TRACE_FN("ui_plan_view___seg_tab", "src/ui_plan_view.ben", 9);
  BEN_TRACE_LINE(10);
  auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(11);
  auto fg = th.fg_muted;
  BEN_TRACE_LINE(12);
  if (active) {
    bg = th.accent;
    fg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(15);
  return ui__Button(label, static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(12LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), active, false, true, true, bg, true, fg, (ben::String("plantab:") + ben::to_str(idx)));
}

El ui_plan_view__qml_cairn_plan(const CairnController& ctl, int64_t scroll_y, const CairnTheme& th) {
  BEN_TRACE_FN("ui_plan_view__qml_cairn_plan", "src/ui_plan_view.ben", 17);
  BEN_TRACE_LINE(18);
  auto po = core_config__find_plan(ctl.cfg, ctl.selected_id);
  BEN_TRACE_LINE(19);
  if (po.is_none()) {
    return ui__Scroll(scroll_y, static_cast<int64_t>(24LL), static_cast<int64_t>(14LL), static_cast<int64_t>(1LL), [&]() { auto _v0 = ui__Label(ben::String("Select a backup plan from the sidebar."), static_cast<int64_t>(14LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  }
  BEN_TRACE_LINE(23);
  auto pl = po.unwrap();
  BEN_TRACE_LINE(24);
  auto rname = pl.repo_id;
  BEN_TRACE_LINE(25);
  auto ro = core_config__find_repo(ctl.cfg, pl.repo_id);
  BEN_TRACE_LINE(26);
  if (ro.is_some()) {
    rname = ro.unwrap().name;
  }
  BEN_TRACE_LINE(29);
  auto sched_sum = core_config__schedule_human_summary(pl.schedule);
  BEN_TRACE_LINE(30);
  auto ret_sum = core_config__retention_human_summary(pl.retention);
  BEN_TRACE_LINE(31);
  auto prune_note = ben::String("Marks snapshots forgotten (prune runs on repo schedule)");
  BEN_TRACE_LINE(32);
  if (pl.retention.prune_after_forget) {
    prune_note = ben::String("Prunes unused data immediately after forget");
  }
  BEN_TRACE_LINE(35);
  ben::Array<El> path_pills;
  BEN_TRACE_LINE(36);
  { auto __ben_iter = pl.paths;
  for (const auto& p : __ben_iter) {
    path_pills.push_back(ui__Button(p, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), static_cast<int64_t>(12LL), true, false, false, true, th.bg, true, th.fg, ben::String("")));
  } }
  BEN_TRACE_LINE(38);
  if (path_pills.empty()) {
    path_pills.push_back(ui__Label(ben::String("No folders configured"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")));
  }
  BEN_TRACE_LINE(41);
  ben::Array<CachedSnapshot> snaps;
  BEN_TRACE_LINE(42);
  { auto __ben_iter = ctl.selected_snaps;
  for (const auto& s : __ben_iter) {
    if ((s.plan_id == pl.id)) {
      snaps.push_back(s);
    }
  } }
  BEN_TRACE_LINE(45);
  if (snaps.empty()) {
    snaps = ctl.selected_snaps;
  }
  BEN_TRACE_LINE(48);
  ben::Array<OperationRecord> ops;
  BEN_TRACE_LINE(49);
  { auto __ben_iter = ctl.operations;
  for (const auto& op : __ben_iter) {
    if ((op.plan_id == pl.id)) {
      ops.push_back(op);
    }
  } }
  BEN_TRACE_LINE(53);
  ben::Array<El> items = ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(48LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(pl.name, static_cast<int64_t>(22LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label((ben::String("Destination: ") + ben::to_str(rname) + ben::String("  ·  ") + ben::to_str(sched_sum)), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(ben::String("Back Up Now"), static_cast<int64_t>(116LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("backup:") + ben::to_str(pl.id))), ui__Button(ben::String("Dry Run"), static_cast<int64_t>(84LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("dryrun:") + ben::to_str(pl.id))), ui__Button(ben::String("Edit…"), static_cast<int64_t>(74LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("action:edit_plan:") + ben::to_str(pl.id))), ui__Button(ben::String("Delete"), static_cast<int64_t>(74LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL), static_cast<int64_t>(45LL)), true, th.danger, (ben::String("del_plan_ask:") + ben::to_str(pl.id))))), ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(0LL), static_cast<int64_t>(92LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(92LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Schedule (systemd timer)"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label(sched_sum, static_cast<int64_t>(14LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label((ben::String("OnCalendar: ") + ben::to_str(core_config__to_on_calendar(pl.schedule))), static_cast<int64_t>(11LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_dim, ben::String("")))), ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(92LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Retention Policy"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Button(ben::String("Apply Now"), static_cast<int64_t>(98LL), static_cast<int64_t>(24LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("forget_plan:") + ben::to_str(pl.id))))), ui__Label(ret_sum, static_cast<int64_t>(14LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(prune_note, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_dim, ben::String("")))))), ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Folders Backed Up (") + ben::to_str(__ben_field_or_len(pl.paths)) + ben::String(")")), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Flow(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), path_pills), ui__Label((ben::String("Exclusions: ") + ben::to_str(__ben_field_or_len(pl.excludes)) + ben::String(" pattern(s)")), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_dim, ben::String("")))), ui__Row(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(2LL), static_cast<int64_t>(2LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), true, th.card_bg, ben::String(""), ben::make_arr_or_tup(ui_plan_view___seg_tab((ben::String("Snapshots (") + ben::to_str(__ben_field_or_len(snaps)) + ben::String(")")), static_cast<int64_t>(0LL), (ctl.plan_tab == static_cast<int64_t>(0LL)), th), ui_plan_view___seg_tab((ben::String("History (") + ben::to_str(__ben_field_or_len(ops)) + ben::String(")")), static_cast<int64_t>(1LL), (ctl.plan_tab == static_cast<int64_t>(1LL)), th))), ui__Spacer(static_cast<int64_t>(1LL)))));
  BEN_TRACE_LINE(93);
  if ((ctl.plan_tab == static_cast<int64_t>(0LL))) {
    ben::Array<El> srows;
    { auto __ben_iter = snaps;
    for (const auto& sn : __ben_iter) {
      srows.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(sn.short_id, static_cast<int64_t>(13LL), true, true, static_cast<int64_t>(84LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.accent, ben::String("")), ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(sn.time, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(string__join(sn.paths, ben::String(", ")), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(ben::String("Browse & Restore…"), static_cast<int64_t>(140LL), static_cast<int64_t>(28LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("browse:") + ben::to_str(pl.repo_id) + ben::String(":") + ben::to_str(sn.snapshot_id))))));
    } }
    if (srows.empty()) {
      srows.push_back(ui__Label(ben::String("No cached snapshots for this plan yet. Run Back Up Now or refresh repo."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_muted, ben::String("")));
    }
    items.push_back(ui__Group(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, srows));
  } else {
    ben::Array<El> orows;
    { auto __ben_iter = ops;
    for (const auto& op : __ben_iter) {
      auto dot_c = ui_theme__status_color(th, ben::RsValue::field_or_status(op));
      orows.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(38LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, (ben::String("oplog:") + ben::to_str(op.id)), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), true, dot_c, ben::String(""), {}), ui__Label((ben::to_str(op.kind) + ben::String(" (") + ben::to_str(ben::RsValue::field_or_status(op)) + ben::String(")")), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(150LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label((ben::String("+") + ben::to_str(core_util__human_bytes(op.bytes_added)) + ben::String("  ·  ") + ben::to_str(op.files_new) + ben::String(" new")), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label(core_util__fmt_rel_ms(op.started_at), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(80LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg_muted, ben::String("")))));
    } }
    if (orows.empty()) {
      orows.push_back(ui__Label(ben::String("No operations recorded for this plan yet."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_muted, ben::String("")));
    }
    items.push_back(ui__Group(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, orows));
  }
  BEN_TRACE_LINE(121);
  return ui__Scroll(scroll_y, static_cast<int64_t>(24LL), static_cast<int64_t>(14LL), static_cast<int64_t>(1LL), items);
}

