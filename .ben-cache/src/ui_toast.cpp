#include "ben_common.hpp"

El ui_toast__qml_cairn_toast(const CairnController& ctl, int64_t win_w, int64_t win_h, const CairnTheme& th) {
  BEN_TRACE_FN("ui_toast__qml_cairn_toast", "src/ui_toast.ben", 6);
  BEN_TRACE_LINE(7);
  auto bg = ui__rgba(static_cast<int64_t>(32LL), static_cast<int64_t>(34LL), static_cast<int64_t>(40LL), static_cast<int64_t>(245LL));
  BEN_TRACE_LINE(8);
  auto rim = th.glass_rim;
  BEN_TRACE_LINE(9);
  auto fg = th.fg;
  BEN_TRACE_LINE(10);
  if (ctl.toast_err) {
    bg = ui__rgba(static_cast<int64_t>(78LL), static_cast<int64_t>(24LL), static_cast<int64_t>(24LL), static_cast<int64_t>(245LL));
    rim = ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL), static_cast<int64_t>(140LL));
  }
  BEN_TRACE_LINE(13);
  int64_t tw = static_cast<int64_t>(460LL);
  BEN_TRACE_LINE(14);
  auto tx = ((win_w - tw) / static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(15);
  auto ty = (win_h - static_cast<int64_t>(64LL));
  BEN_TRACE_LINE(16);
  return ui__Popup(tx, ty, tw, ben::String("toast:close"), [&]() { auto _v0 = ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(10LL), tw, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), bg, rim, ben::String("toast:close"), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ctl.toast_msg, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, ben::String("")), ui__Button(ben::String("@icon:dialog-close-symbolic|edit-delete-symbolic"), static_cast<int64_t>(24LL), static_cast<int64_t>(24LL), static_cast<int64_t>(5LL), static_cast<int64_t>(12LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(20LL)), true, fg, ben::String("toast:close")))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

