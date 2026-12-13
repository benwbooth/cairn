#include "ben_common.hpp"

El ui_repo_sheet___kind_pill(const ben::String& label, const ben::String& k, const ben::String& cur, const CairnTheme& th) {
  BEN_TRACE_FN("ui_repo_sheet___kind_pill", "src/ui_repo_sheet.ben", 7);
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
  return ui__Button(label, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(12LL), static_cast<int64_t>(13LL), static_cast<int64_t>(12LL), (cur == k), false, true, true, bg, true, fg, (ben::String("repoform:kind:") + ben::to_str(k)));
}

El ui_repo_sheet__qml_cairn_repo_sheet(const CairnController& ctl, int64_t win_w, int64_t win_h, const CairnTheme& th) {
  BEN_TRACE_FN("ui_repo_sheet__qml_cairn_repo_sheet", "src/ui_repo_sheet.ben", 15);
  BEN_TRACE_LINE(16);
  auto title = ben::String("Add Repository");
  BEN_TRACE_LINE(17);
  if ((!ctl.repo_edit_id.empty())) {
    title = ben::String("Edit Repository");
  }
  BEN_TRACE_LINE(20);
  ben::Array<El> kids = ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(title, static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui_modal__sheet_close_btn(th))), ui__Label(ben::String("Name"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__TextField(ctl.repo_name, ben::String("Backblaze B2 / Home NAS"), (ctl.focused_field == ben::String("repo_name")), static_cast<int64_t>(480LL), ben::String("focus:repo_name"), ben::String(""), static_cast<int64_t>(0LL)), ui__Label(ben::String("Backend"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui_repo_sheet___kind_pill(ben::String("rclone"), ben::String("rclone"), ctl.repo_kind, th), ui_repo_sheet___kind_pill(ben::String("Local"), ben::String("local"), ctl.repo_kind, th), ui_repo_sheet___kind_pill(ben::String("S3"), ben::String("s3"), ctl.repo_kind, th), ui_repo_sheet___kind_pill(ben::String("Backblaze B2"), ben::String("b2"), ctl.repo_kind, th))));
  BEN_TRACE_LINE(36);
  if ((ctl.repo_kind == ben::String("rclone"))) {
    kids.push_back(ui__Label(ben::String("rclone Remote"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")));
    kids.push_back(ui__TextField(ctl.repo_rclone_remote, ben::String("remote-name"), (ctl.focused_field == ben::String("repo_rclone_remote")), static_cast<int64_t>(480LL), ben::String("focus:repo_rclone_remote"), ben::String(""), static_cast<int64_t>(0LL)));
    kids.push_back(ui__Label(ben::String("Folder Path inside Remote"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")));
    kids.push_back(ui__TextField(ctl.repo_rclone_path, ben::String("Backups/cairn"), (ctl.focused_field == ben::String("repo_rclone_path")), static_cast<int64_t>(480LL), ben::String("focus:repo_rclone_path"), ben::String(""), static_cast<int64_t>(0LL)));
  } else {
    kids.push_back(ui__Label(ben::String("Repository URI"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")));
    kids.push_back(ui__TextField(ctl.repo_uri, ben::String("/mnt/backup/cairn or b2:bucket"), (ctl.focused_field == ben::String("repo_uri")), static_cast<int64_t>(480LL), ben::String("focus:repo_uri"), ben::String(""), static_cast<int64_t>(0LL)));
  }
  BEN_TRACE_LINE(45);
  kids.push_back(ui__Label(ben::String("Repository Password (or Password File)"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")));
  BEN_TRACE_LINE(46);
  kids.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__TextField(ctl.repo_pw, ben::String("Generated or existing passphrase"), (ctl.focused_field == ben::String("repo_pw")), static_cast<int64_t>(376LL), ben::String("focus:repo_pw"), ben::String(""), static_cast<int64_t>(0LL)), ui__Button(ben::String("Generate"), static_cast<int64_t>(96LL), static_cast<int64_t>(30LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("repoform:genpw")))));
  BEN_TRACE_LINE(50);
  kids.push_back(ui__Row(static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Checkbox(ben::String("Auto-unlock stale locks"), ctl.repo_auto_unlock, static_cast<int64_t>(0LL), ben::String("repoform:auto_unlock")), ui__Checkbox(ben::String("Weekly Prune"), ctl.repo_prune_on, static_cast<int64_t>(0LL), ben::String("repoform:prune_on")), ui__Checkbox(ben::String("Weekly Check"), ctl.repo_check_on, static_cast<int64_t>(0LL), ben::String("repoform:check_on")))));
  BEN_TRACE_LINE(55);
  kids.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Cancel"), static_cast<int64_t>(86LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(54LL), static_cast<int64_t>(55LL), static_cast<int64_t>(59LL)), true, th.fg, ben::String("sheet:close")), ui__Button(ben::String("Save Repository"), static_cast<int64_t>(136LL), static_cast<int64_t>(32LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("repoform:save")))));
  BEN_TRACE_LINE(61);
  return ui_modal__modal_sheet(win_w, win_h, static_cast<int64_t>(520LL), th, kids);
}

