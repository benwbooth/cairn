#include "ben_common.hpp"

ben::String ui_main_window___page_title(const CairnController& ctl) {
  BEN_TRACE_FN("ui_main_window___page_title", "src/ui_main_window.ben", 31);
  BEN_TRACE_LINE(32);
  if ((ctl.active_page == ben::String("overview"))) {
    return ben::String("Overview");
  }
  BEN_TRACE_LINE(34);
  if ((ctl.active_page == ben::String("activity"))) {
    return ben::String("Activity");
  }
  BEN_TRACE_LINE(36);
  if ((ctl.active_page == ben::String("schedules"))) {
    return ben::String("Schedules");
  }
  BEN_TRACE_LINE(38);
  if ((ctl.active_page == ben::String("plan"))) {
    auto po = core_config__find_plan(ctl.cfg, ctl.selected_id);
    if (po.is_some()) {
      return po.unwrap().name;
    }
    return ben::String("Backup Plan");
  }
  BEN_TRACE_LINE(43);
  if ((ctl.active_page == ben::String("repo"))) {
    auto ro = core_config__find_repo(ctl.cfg, ctl.selected_id);
    if (ro.is_some()) {
      return ro.unwrap().name;
    }
    return ben::String("Repository");
  }
  BEN_TRACE_LINE(48);
  if ((ctl.active_page == ben::String("btrfs"))) {
    auto bo = core_config__find_btrfs_plan(ctl.cfg, ctl.selected_id);
    if (bo.is_some()) {
      return bo.unwrap().name;
    }
    return ben::String("Btrfs Snapshots");
  }
  BEN_TRACE_LINE(53);
  return ben::String("Cairn");
}

CairnIds ui_main_window__qml_cairn_window(const CairnController& ctl, int64_t win_w, int64_t win_h, int64_t scroll_y) {
  BEN_TRACE_FN("ui_main_window__qml_cairn_window", "src/ui_main_window.ben", 55);
  BEN_TRACE_LINE(56);
  auto th = ui_theme__for_mode(ctl.dark_theme);
  BEN_TRACE_LINE(57);
  auto ui_th = ui__hearth_dark();
  BEN_TRACE_LINE(58);
  if ((!ctl.dark_theme)) {
    ui_th = ui__hearth_light();
  }
  BEN_TRACE_LINE(61);
  ben::Array<El> hdr_kids;
  BEN_TRACE_LINE(62);
  if ((!ctl.sidebar_open)) {
    hdr_kids.push_back(ui__Button(ben::String("@icon:sidebar"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), static_cast<int64_t>(4LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), true, th.fg, ben::String("sidebar:toggle")));
  }
  BEN_TRACE_LINE(64);
  hdr_kids.push_back(ui__Label(ui_main_window___page_title(ctl), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")));
  BEN_TRACE_LINE(65);
  if ((!ctl.live_ops.empty())) {
    hdr_kids.push_back(ui__Button((ben::to_str(__ben_field_or_len(ctl.live_ops)) + ben::String(" running")), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, true, ui__rgba(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(42LL)), true, th.accent, ben::String("nav:overview")));
  }
  BEN_TRACE_LINE(67);
  hdr_kids.push_back(ui__Button(ben::String("@icon:refresh"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), static_cast<int64_t>(5LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), true, th.fg, ben::String("action:refresh")));
  BEN_TRACE_LINE(68);
  hdr_kids.push_back(ui__Button(ben::String("@icon:configure|preferences-system"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), static_cast<int64_t>(5LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), true, th.fg, ben::String("action:settings")));
  BEN_TRACE_LINE(69);
  hdr_kids.push_back(ui__Button(ben::String("@icon:menu"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), static_cast<int64_t>(5LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), true, th.fg, ben::String("menu:toggle")));
  BEN_TRACE_LINE(70);
  hdr_kids.push_back(ui__ChromeButtons());
  BEN_TRACE_LINE(72);
  auto body_el = ui_overview_view__qml_cairn_overview(ctl, scroll_y, th);
  BEN_TRACE_LINE(73);
  if ((ctl.active_page == ben::String("activity"))) {
    body_el = ui_activity_view__qml_cairn_activity(ctl, scroll_y, th);
  } else {
    if ((ctl.active_page == ben::String("schedules"))) {
      body_el = ui_schedules_view__qml_cairn_schedules(ctl, scroll_y, th);
    } else {
      if ((ctl.active_page == ben::String("plan"))) {
        body_el = ui_plan_view__qml_cairn_plan(ctl, scroll_y, th);
      } else {
        if ((ctl.active_page == ben::String("repo"))) {
          body_el = ui_repo_view__qml_cairn_repo(ctl, scroll_y, th);
        } else {
          if ((ctl.active_page == ben::String("btrfs"))) {
            body_el = ui_btrfs_view__qml_cairn_btrfs(ctl, scroll_y, th);
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(84);
  auto main_col = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, th.bg, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(10LL), static_cast<int64_t>(46LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.bg, ben::String("window:drag"), hdr_kids), ui__Divider(), ben::move(body_el)));
  BEN_TRACE_LINE(90);
  ben::Array<El> split_kids;
  BEN_TRACE_LINE(91);
  if (ctl.sidebar_open) {
    split_kids.push_back(ui_sidebar__qml_cairn_sidebar(ctl, th));
    split_kids.push_back(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.divider, ben::String(""), {}));
  }
  BEN_TRACE_LINE(94);
  split_kids.push_back(ben::move(main_col));
  BEN_TRACE_LINE(96);
  ben::Array<El> root_kids = [&]() { auto _v0 = ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), true, th.bg, ben::String(""), split_kids); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(100);
  if ((ctl.active_sheet == ben::String("repo"))) {
    root_kids.push_back(ui_repo_sheet__qml_cairn_repo_sheet(ctl, win_w, win_h, th));
  } else {
    if ((ctl.active_sheet == ben::String("plan"))) {
      root_kids.push_back(ui_plan_sheet__qml_cairn_plan_sheet(ctl, win_w, win_h, th));
    } else {
      if ((ctl.active_sheet == ben::String("btrfs"))) {
        root_kids.push_back(ui_btrfs_sheet__qml_cairn_btrfs_sheet(ctl, win_w, win_h, th));
      } else {
        if ((ctl.active_sheet == ben::String("settings"))) {
          root_kids.push_back(ui_settings_sheet__qml_cairn_settings_sheet(ctl, win_w, win_h, th));
        } else {
          if ((ctl.active_sheet == ben::String("confirm"))) {
            root_kids.push_back(ui_confirm_sheet__qml_cairn_confirm_sheet(ctl, win_w, win_h, th));
          } else {
            if ((ctl.active_sheet == ben::String("oplog"))) {
              root_kids.push_back(ui_op_log_sheet__qml_cairn_op_log_sheet(ctl, win_w, win_h, th));
            } else {
              if ((ctl.active_sheet == ben::String("browser"))) {
                root_kids.push_back(ui_snapshot_browser_sheet__qml_cairn_snapshot_browser_sheet(ctl, win_w, win_h, th));
              } else {
                if ((ctl.active_sheet == ben::String("console"))) {
                  root_kids.push_back(ui_console_sheet__qml_cairn_console_sheet(ctl, win_w, win_h, th));
                } else {
                  if ((ctl.active_sheet == ben::String("help"))) {
                    root_kids.push_back(ui_help_window__qml_cairn_help_window(ctl, win_w, win_h, th));
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(119);
  if (ctl.show_app_menu) {
    root_kids.push_back(ui_app_menu__qml_cairn_app_menu(ctl, win_w, th));
  }
  BEN_TRACE_LINE(122);
  if ((!ctl.toast_msg.empty())) {
    root_kids.push_back(ui_toast__qml_cairn_toast(ctl, win_w, win_h, th));
  }
  BEN_TRACE_LINE(125);
  auto root = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, th.bg, root_kids);
  BEN_TRACE_LINE(126);
  auto tree = ui__build_themed(root, ui_th, win_w, win_h);
  BEN_TRACE_LINE(128);
  int64_t sid = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(129);
  int64_t idx = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(130);
  while ((idx < __ben_field_or_len(tree.nodes))) {
    if ((tree.nodes[idx].kind == ben::String("scroll"))) {
      sid = idx;
      break;
    }
    idx += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(136);
  return CairnIds{ben::move(tree), sid};
}

