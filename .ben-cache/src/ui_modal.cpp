#include "ben_common.hpp"

El ui_modal__modal_sheet(int64_t win_w, int64_t win_h, int64_t card_w, const CairnTheme& th, const ben::Array<El>& kids) {
  BEN_TRACE_FN("ui_modal__modal_sheet", "src/ui_modal.ben", 5);
  BEN_TRACE_LINE(6);
  auto glass_bg = ui__rgba(static_cast<int64_t>(34LL), static_cast<int64_t>(35LL), static_cast<int64_t>(40LL), static_cast<int64_t>(246LL));
  BEN_TRACE_LINE(7);
  if ((!th.dark)) {
    glass_bg = ui__rgba(static_cast<int64_t>(248LL), static_cast<int64_t>(248LL), static_cast<int64_t>(250LL), static_cast<int64_t>(246LL));
  }
  BEN_TRACE_LINE(9);
  auto card = ui__Card(static_cast<int64_t>(20LL), static_cast<int64_t>(10LL), card_w, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), glass_bg, th.glass_rim, ben::String("focus:keep"), kids);
  BEN_TRACE_LINE(10);
  return ui__Popup(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), win_w, ben::String("sheet:close"), [&]() { auto _v0 = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), win_w, win_h, static_cast<int64_t>(0LL), true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(145LL)), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ben::move(card), ui__Spacer(static_cast<int64_t>(1LL)))), ui__Spacer(static_cast<int64_t>(1LL)))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_modal__sheet_close_btn(const CairnTheme& th) {
  BEN_TRACE_FN("ui_modal__sheet_close_btn", "src/ui_modal.ben", 22);
  BEN_TRACE_LINE(23);
  return ui__Button(ben::String("@icon:dialog-close-symbolic|edit-delete-symbolic"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), static_cast<int64_t>(6LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("sheet:close"));
}

