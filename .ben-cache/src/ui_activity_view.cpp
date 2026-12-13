#include "ben_common.hpp"

bool ui_activity_view___matches_filter(const OperationRecord& op, int64_t f, const ben::String& q) {
  BEN_TRACE_FN("ui_activity_view___matches_filter", "src/ui_activity_view.ben", 10);
  BEN_TRACE_LINE(11);
  if (((f == static_cast<int64_t>(1LL)) && (op.kind != ben::String("backup")))) {
    return false;
  }
  BEN_TRACE_LINE(13);
  if (((f == static_cast<int64_t>(2LL)) && (op.kind != ben::String("restore")))) {
    return false;
  }
  BEN_TRACE_LINE(15);
  if ((((((((f == static_cast<int64_t>(3LL)) && (op.kind != ben::String("forget"))) && (op.kind != ben::String("prune"))) && (op.kind != ben::String("check"))) && (op.kind != ben::String("unlock"))) && (op.kind != ben::String("init"))) && (op.kind != ben::String("custom")))) {
    return false;
  }
  BEN_TRACE_LINE(17);
  if ((((f == static_cast<int64_t>(4LL)) && (ben::RsValue::field_or_status(op) != ben::String("error"))) && (ben::RsValue::field_or_status(op) != ben::String("warning")))) {
    return false;
  }
  BEN_TRACE_LINE(19);
  auto qt = string__to_ascii_lower(q.trim());
  BEN_TRACE_LINE(20);
  if (qt.empty()) {
    return true;
  }
  BEN_TRACE_LINE(22);
  auto hay = string__to_ascii_lower((ben::to_str(op.kind) + ben::String(" ") + ben::to_str(ben::RsValue::field_or_status(op)) + ben::String(" ") + ben::to_str(op.repo_id) + ben::String(" ") + ben::to_str(op.plan_id) + ben::String(" ") + ben::to_str(op.error_message) + ben::String(" ") + ben::to_str(op.snapshot_id)));
  BEN_TRACE_LINE(23);
  return ben::contains_any(hay, qt);
}

El ui_activity_view___seg_btn(const ben::String& label, int64_t idx, bool active, const CairnTheme& th) {
  BEN_TRACE_FN("ui_activity_view___seg_btn", "src/ui_activity_view.ben", 25);
  BEN_TRACE_LINE(26);
  auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(27);
  auto fg = th.fg_muted;
  BEN_TRACE_LINE(28);
  if (active) {
    bg = th.accent;
    fg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(31);
  return ui__Button(label, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(12LL), active, false, true, true, bg, true, fg, (ben::String("actfilter:") + ben::to_str(idx)));
}

El ui_activity_view__qml_cairn_activity(const CairnController& ctl, int64_t scroll_y, const CairnTheme& th) {
  BEN_TRACE_FN("ui_activity_view__qml_cairn_activity", "src/ui_activity_view.ben", 33);
  BEN_TRACE_LINE(34);
  ben::Array<El> items;
  BEN_TRACE_LINE(36);
  ben::Array<El> hdr_kids = ben::make_arr_or_tup(ui__Label(ben::String("Activity"), static_cast<int64_t>(22LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__TextField(ctl.activity_search, ben::String("Filter history…"), (ctl.focused_field == ben::String("activity_search")), static_cast<int64_t>(180LL), ben::String("focus:activity_search"), ben::String(""), static_cast<int64_t>(0LL)), ui__Row(static_cast<int64_t>(2LL), static_cast<int64_t>(2LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(15LL), true, th.card_bg, ben::String(""), ben::make_arr_or_tup(ui_activity_view___seg_btn(ben::String("All"), static_cast<int64_t>(0LL), (ctl.activity_filter == static_cast<int64_t>(0LL)), th), ui_activity_view___seg_btn(ben::String("Backups"), static_cast<int64_t>(1LL), (ctl.activity_filter == static_cast<int64_t>(1LL)), th), ui_activity_view___seg_btn(ben::String("Restores"), static_cast<int64_t>(2LL), (ctl.activity_filter == static_cast<int64_t>(2LL)), th), ui_activity_view___seg_btn(ben::String("Maintenance"), static_cast<int64_t>(3LL), (ctl.activity_filter == static_cast<int64_t>(3LL)), th), ui_activity_view___seg_btn(ben::String("Issues"), static_cast<int64_t>(4LL), (ctl.activity_filter == static_cast<int64_t>(4LL)), th))));
  BEN_TRACE_LINE(47);
  auto has_errs = false;
  BEN_TRACE_LINE(48);
  { auto __ben_iter = ctl.operations;
  for (const auto& op : __ben_iter) {
    if ((((ben::RsValue::field_or_status(op) == ben::String("error")) || (ben::RsValue::field_or_status(op) == ben::String("warning"))) || (ben::RsValue::field_or_status(op) == ben::String("cancelled")))) {
      has_errs = true;
      break;
    }
  } }
  BEN_TRACE_LINE(52);
  if (has_errs) {
    hdr_kids.push_back(ui__Button(ben::String("Clear Errors"), static_cast<int64_t>(96LL), static_cast<int64_t>(30LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("act:clear_errors")));
  }
  BEN_TRACE_LINE(54);
  if ((!ctl.operations.empty())) {
    hdr_kids.push_back(ui__Button(ben::String("Clear"), static_cast<int64_t>(64LL), static_cast<int64_t>(30LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("act:clear_history_ask")));
  }
  BEN_TRACE_LINE(57);
  items.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(36LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), hdr_kids));
  BEN_TRACE_LINE(59);
  ben::Array<El> rows;
  BEN_TRACE_LINE(60);
  { auto __ben_iter = ctl.operations;
  for (const auto& op : __ben_iter) {
    if ((!ui_activity_view___matches_filter(op, ctl.activity_filter, ctl.activity_search))) {
      continue;
    }
    auto tgt = op.repo_id;
    if ((!op.plan_id.empty())) {
      auto po = core_config__find_plan(ctl.cfg, op.plan_id);
      if (po.is_some()) {
        tgt = po.unwrap().name;
      } else {
        tgt = op.plan_id;
      }
    } else {
      auto ro = core_config__find_repo(ctl.cfg, op.repo_id);
      if (ro.is_some()) {
        tgt = ro.unwrap().name;
      }
    }
    auto sub = (ben::String("Completed (") + ben::to_str(ben::RsValue::field_or_status(op)) + ben::String(")"));
    auto sub_c = th.fg_muted;
    if ((!op.error_message.empty())) {
      sub = op.error_message;
      sub_c = th.danger;
    } else {
      if ((op.kind == ben::String("backup"))) {
        sub = (ben::to_str(op.files_new) + ben::String(" new, ") + ben::to_str(op.files_changed) + ben::String(" changed  ·  +") + ben::to_str(core_util__human_bytes(op.bytes_added)));
        if ((!op.snapshot_id.empty())) {
          sub += (ben::String("  ·  ") + ben::to_str(op.snapshot_id));
        }
      } else {
        if ((!op.snapshot_id.empty())) {
          sub = (ben::String("Snapshot ") + ben::to_str(op.snapshot_id));
        }
      }
    }
    auto dot_c = ui_theme__status_color(th, ben::RsValue::field_or_status(op));
    auto dur = core_util__fmt_duration(op.started_at, op.finished_at);
    auto dt = core_util__fmt_date_ms(op.started_at);
    rows.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(46LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, (ben::String("oplog:") + ben::to_str(op.id)), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(9LL), static_cast<int64_t>(9LL), static_cast<int64_t>(0LL), static_cast<int64_t>(5LL), true, dot_c, ben::String(""), {}), ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::to_str(op.kind) + ben::String("  ·  ") + ben::to_str(tgt)), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(op.trigger, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(6LL), static_cast<int64_t>(9LL), static_cast<int64_t>(11LL), true, false, false, true, th.bg, true, th.fg_muted, ben::String("")))), ui__Label(sub, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), sub_c, ben::String("")))), ui__Label(dur, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(54LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg_muted, ben::String("")), ui__Label(dt, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(120LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg_muted, ben::String("")), ui__Button(ben::String("@icon:dialog-close-symbolic|edit-delete-symbolic"), static_cast<int64_t>(26LL), static_cast<int64_t>(26LL), static_cast<int64_t>(5LL), static_cast<int64_t>(13LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), true, th.fg_muted, (ben::String("op_del:") + ben::to_str(op.id))))));
  } }
  BEN_TRACE_LINE(102);
  if (rows.empty()) {
    rows.push_back(ui__Label(ben::String("No matching operations."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_muted, ben::String("")));
  }
  BEN_TRACE_LINE(105);
  items.push_back(ui__Group(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, rows));
  BEN_TRACE_LINE(106);
  return ui__Scroll(scroll_y, static_cast<int64_t>(24LL), static_cast<int64_t>(14LL), static_cast<int64_t>(1LL), items);
}

