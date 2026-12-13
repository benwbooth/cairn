#include "ben_common.hpp"

El ui_repo_view___seg_tab(const ben::String& label, int64_t idx, bool active, const CairnTheme& th) {
  BEN_TRACE_FN("ui_repo_view___seg_tab", "src/ui_repo_view.ben", 11);
  BEN_TRACE_LINE(12);
  auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(13);
  auto fg = th.fg_muted;
  BEN_TRACE_LINE(14);
  if (active) {
    bg = th.accent;
    fg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(17);
  return ui__Button(label, static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(12LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), active, false, true, true, bg, true, fg, (ben::String("repotab:") + ben::to_str(idx)));
}

El ui_repo_view__qml_cairn_repo(const CairnController& ctl, int64_t scroll_y, const CairnTheme& th) {
  BEN_TRACE_FN("ui_repo_view__qml_cairn_repo", "src/ui_repo_view.ben", 19);
  BEN_TRACE_LINE(20);
  auto ro = core_config__find_repo(ctl.cfg, ctl.selected_id);
  BEN_TRACE_LINE(21);
  if (ro.is_none()) {
    return ui__Scroll(scroll_y, static_cast<int64_t>(24LL), static_cast<int64_t>(14LL), static_cast<int64_t>(1LL), [&]() { auto _v0 = ui__Label(ben::String("Select a repository from the sidebar."), static_cast<int64_t>(14LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  }
  BEN_TRACE_LINE(25);
  auto rp = ro.unwrap();
  BEN_TRACE_LINE(26);
  auto db = core_db__open_db();
  BEN_TRACE_LINE(27);
  auto st_opt = core_db__get_repo_stats(db, rp.id);
  BEN_TRACE_LINE(28);
  sqlite__close(db);
  BEN_TRACE_LINE(29);
  auto stored_s = ben::String("—");
  BEN_TRACE_LINE(30);
  auto stored_sub = ben::String("Click Recalculate Stats");
  BEN_TRACE_LINE(31);
  auto raw_s = ben::String("—");
  BEN_TRACE_LINE(32);
  auto raw_sub = ben::String("Restore footprint");
  BEN_TRACE_LINE(33);
  auto files_sub = ben::String("Cached snapshot count");
  BEN_TRACE_LINE(34);
  if (st_opt.is_some()) {
    auto st = st_opt.unwrap();
    stored_s = core_util__human_bytes(st.total_size);
    stored_sub = (ben::String("Updated ") + ben::to_str(core_util__fmt_rel_ms(st.updated_at)));
    if ((st.raw_size > static_cast<int64_t>(0LL))) {
      raw_s = core_util__human_bytes(st.raw_size);
      if ((st.total_size > static_cast<int64_t>(0LL))) {
        auto ratio10 = ((st.raw_size * static_cast<int64_t>(10LL)) / st.total_size);
        raw_sub = (ben::to_str((ratio10 / static_cast<int64_t>(10LL))) + ben::String(".") + ben::to_str((ratio10 % static_cast<int64_t>(10LL))) + ben::String("× dedup / compress"));
      }
    }
    files_sub = (ben::to_str(st.total_file_count) + ben::String(" total files"));
  }
  BEN_TRACE_LINE(45);
  auto maint_val = ben::String("Manual");
  BEN_TRACE_LINE(46);
  if ((rp.prune_policy.enabled || rp.check_policy.enabled)) {
    maint_val = ben::String("Scheduled");
  }
  BEN_TRACE_LINE(48);
  auto p_st = ben::String("Prune off");
  BEN_TRACE_LINE(49);
  if (rp.prune_policy.enabled) {
    p_st = ben::String("Prune ON");
  }
  BEN_TRACE_LINE(51);
  auto c_st = ben::String("Check off");
  BEN_TRACE_LINE(52);
  if (rp.check_policy.enabled) {
    c_st = ben::String("Check ON");
  }
  BEN_TRACE_LINE(55);
  ben::Array<OperationRecord> ops;
  BEN_TRACE_LINE(56);
  { auto __ben_iter = ctl.operations;
  for (const auto& op : __ben_iter) {
    if ((op.repo_id == rp.id)) {
      ops.push_back(op);
    }
  } }
  BEN_TRACE_LINE(60);
  ben::Array<El> items = ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(48LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(rp.name, static_cast<int64_t>(22LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(string__to_ascii_lower(rp.kind), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(8LL), static_cast<int64_t>(11LL), static_cast<int64_t>(11LL), true, false, false, true, ui__rgba(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(40LL)), true, th.accent, ben::String("")))), ui__Label(rp.uri, static_cast<int64_t>(12LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(ben::String("Refresh"), static_cast<int64_t>(84LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("repo_op:refresh:") + ben::to_str(rp.id))), ui__Button(ben::String("Console…"), static_cast<int64_t>(102LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("console:") + ben::to_str(rp.id))), ui__Button(ben::String("Edit…"), static_cast<int64_t>(76LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("action:edit_repo:") + ben::to_str(rp.id))), ui__Button(ben::String("Delete"), static_cast<int64_t>(76LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL), static_cast<int64_t>(45LL)), true, th.danger, (ben::String("del_repo_ask:") + ben::to_str(rp.id))))), ui__Flow(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), ben::make_arr_or_tup(ui__Button(ben::String("Check Integrity"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(12LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("repo_op:check:") + ben::to_str(rp.id))), ui__Button(ben::String("Prune Unused Data"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(12LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("repo_op:prune:") + ben::to_str(rp.id))), ui__Button(ben::String("Recalculate Stats"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(12LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("repo_op:stats:") + ben::to_str(rp.id))), ui__Button(ben::String("Unlock"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(12LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("repo_op:unlock:") + ben::to_str(rp.id))), ui__Button(ben::String("New Plan for Repo…"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("action:new_plan_repo:") + ben::to_str(rp.id))))), ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(0LL), static_cast<int64_t>(82LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(82LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Stored (Deduplicated)"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label(stored_s, static_cast<int64_t>(18LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(stored_sub, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_dim, ben::String("")))), ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(82LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Uncompressed Size"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label(raw_s, static_cast<int64_t>(18LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(raw_sub, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_dim, ben::String("")))), ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(82LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Snapshots"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label(ben::to_str(__ben_field_or_len(ctl.selected_snaps)), static_cast<int64_t>(18LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(files_sub, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_dim, ben::String("")))), ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(82LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Maintenance Timers"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label(maint_val, static_cast<int64_t>(18LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label((ben::to_str(p_st) + ben::String("  ·  ") + ben::to_str(c_st)), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_dim, ben::String("")))))), ui__Row(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(2LL), static_cast<int64_t>(2LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), true, th.card_bg, ben::String(""), ben::make_arr_or_tup(ui_repo_view___seg_tab((ben::String("Snapshots (") + ben::to_str(__ben_field_or_len(ctl.selected_snaps)) + ben::String(")")), static_cast<int64_t>(0LL), (ctl.repo_tab == static_cast<int64_t>(0LL)), th), ui_repo_view___seg_tab((ben::String("History (") + ben::to_str(__ben_field_or_len(ops)) + ben::String(")")), static_cast<int64_t>(1LL), (ctl.repo_tab == static_cast<int64_t>(1LL)), th))), ui__Spacer(static_cast<int64_t>(1LL)))));
  BEN_TRACE_LINE(112);
  if ((ctl.repo_tab == static_cast<int64_t>(0LL))) {
    ben::Array<El> srows;
    { auto __ben_iter = ctl.selected_snaps;
    for (const auto& sn : __ben_iter) {
      srows.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(sn.short_id, static_cast<int64_t>(13LL), true, true, static_cast<int64_t>(84LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.accent, ben::String("")), ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(sn.time, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(string__join(sn.paths, ben::String(", ")), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(ben::String("Browse & Restore…"), static_cast<int64_t>(140LL), static_cast<int64_t>(28LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, (ben::String("browse:") + ben::to_str(rp.id) + ben::String(":") + ben::to_str(sn.snapshot_id))))));
    } }
    if (srows.empty()) {
      srows.push_back(ui__Label(ben::String("No cached snapshots yet. Click Refresh or run a backup plan."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_muted, ben::String("")));
    }
    items.push_back(ui__Group(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, srows));
  } else {
    ben::Array<El> orows;
    { auto __ben_iter = ops;
    for (const auto& op : __ben_iter) {
      auto dot_c = ui_theme__status_color(th, ben::RsValue::field_or_status(op));
      orows.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(38LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, (ben::String("oplog:") + ben::to_str(op.id)), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), true, dot_c, ben::String(""), {}), ui__Label((ben::to_str(op.kind) + ben::String(" (") + ben::to_str(ben::RsValue::field_or_status(op)) + ben::String(")")), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(150LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label((ben::to_str(op.plan_id) + ben::String("  ") + ben::to_str(op.error_message)), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label(core_util__fmt_rel_ms(op.started_at), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(80LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg_muted, ben::String("")))));
    } }
    if (orows.empty()) {
      orows.push_back(ui__Label(ben::String("No operations recorded on this repository yet."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_muted, ben::String("")));
    }
    items.push_back(ui__Group(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, orows));
  }
  BEN_TRACE_LINE(140);
  return ui__Scroll(scroll_y, static_cast<int64_t>(24LL), static_cast<int64_t>(14LL), static_cast<int64_t>(1LL), items);
}

