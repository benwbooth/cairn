#include "ben_common.hpp"

bool _detect_dark_theme(const CairnController& ctl) {
  BEN_TRACE_FN("_detect_dark_theme", "src/main.ben", 14);
  BEN_TRACE_LINE(15);
  auto app = ctl.cfg.settings.appearance;
  BEN_TRACE_LINE(16);
  if ((app == ben::String("light"))) {
    return false;
  }
  BEN_TRACE_LINE(18);
  if ((app == ben::String("dark"))) {
    return true;
  }
  BEN_TRACE_LINE(20);
  auto hp = core_paths__hearth_settings_file();
  BEN_TRACE_LINE(21);
  if (fs__path_exists(hp)) {
    auto txt = ben::or_else(fs__read_text(hp), ben::String(""));
    if (ben::contains_any(txt, ben::String("\"light\""))) {
      return false;
    }
  }
  BEN_TRACE_LINE(25);
  return true;
}

int64_t main_run() {
  BEN_TRACE_FN("main_run", "src/main.ben", 27);
  BEN_TRACE_LINE(28);
  auto args = ben::cli_args();
  BEN_TRACE_LINE(29);
  if ((__ben_field_or_len(args) >= static_cast<int64_t>(2LL))) {
    auto first = ben::get_idx<1>(args);
    if (cli__is_command(first)) {
      return cli__run_cli(first, ben::ben_slice(args, static_cast<int64_t>(2LL), static_cast<int64_t>(args.size())));
    }
  }
  BEN_TRACE_LINE(34);
  auto open_page = ben::String("");
  BEN_TRACE_LINE(35);
  auto open_id = ben::String("");
  BEN_TRACE_LINE(36);
  auto screenshot_arg = ben::String("");
  BEN_TRACE_LINE(37);
  int64_t ai = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(38);
  while ((ai < __ben_field_or_len(args))) {
    auto a = args[ai];
    if ((((a == ben::String("--help")) || (a == ben::String("-h"))) || (a == ben::String("help")))) {
      ben::print(cli__usage_text());
      return static_cast<int64_t>(0LL);
    } else {
      if ((((a == ben::String("--version")) || (a == ben::String("-V"))) || (a == ben::String("version")))) {
        ben::print((ben::String("cairn ") + ben::to_str(cli__VERSION())));
        return static_cast<int64_t>(0LL);
      } else {
        if ((a == ben::String("--page"))) {
          if (((ai + static_cast<int64_t>(1LL)) < __ben_field_or_len(args))) {
            open_page = args[(ai + static_cast<int64_t>(1LL))];
            ai += static_cast<int64_t>(1LL);
          }
        } else {
          if ((a == ben::String("--repo"))) {
            if (((ai + static_cast<int64_t>(1LL)) < __ben_field_or_len(args))) {
              open_page = ben::String("repo");
              open_id = args[(ai + static_cast<int64_t>(1LL))];
              ai += static_cast<int64_t>(1LL);
            }
          } else {
            if ((a == ben::String("--plan"))) {
              if (((ai + static_cast<int64_t>(1LL)) < __ben_field_or_len(args))) {
                open_page = ben::String("plan");
                open_id = args[(ai + static_cast<int64_t>(1LL))];
                ai += static_cast<int64_t>(1LL);
              }
            } else {
              if ((a == ben::String("--screenshot"))) {
                if (((ai + static_cast<int64_t>(1LL)) < __ben_field_or_len(args))) {
                  screenshot_arg = args[(ai + static_cast<int64_t>(1LL))];
                  ai += static_cast<int64_t>(1LL);
                }
              } else {
                ben::print((ben::String("cairn: unknown option ") + ben::to_str(a) + ben::String("\n\n") + ben::to_str(cli__usage_text())));
                return static_cast<int64_t>(2LL);
              }
            }
          }
        }
      }
    }
    ai += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(69);
  auto ctl = controller__cairn_controller_new();
  BEN_TRACE_LINE(70);
  ctl.dark_theme = _detect_dark_theme(ctl);
  BEN_TRACE_LINE(71);
  if ((!open_page.empty())) {
    ctl.active_page = ben::move(open_page);
    ctl.selected_id = ben::move(open_id);
    controller__refresh_state(ctl);
  }
  BEN_TRACE_LINE(75);
  auto open_sheet = ben::or_else(ben::env_get(ben::String("CAIRN_OPEN_SHEET")), ben::String(""));
  BEN_TRACE_LINE(76);
  if ((!open_sheet.empty())) {
    if ((open_sheet == ben::String("repo"))) {
      bridge__cairn_bridge_dispatch(ctl, ben::String("action:add_repo"));
    } else {
      if ((open_sheet == ben::String("settings"))) {
        bridge__cairn_bridge_dispatch(ctl, ben::String("action:settings"));
      } else {
        if ((open_sheet == ben::String("menu"))) {
          ctl.show_app_menu = true;
        }
      }
    }
  }
  BEN_TRACE_LINE(84);
  int64_t win_w = static_cast<int64_t>(1120LL);
  BEN_TRACE_LINE(85);
  int64_t win_h = static_cast<int64_t>(740LL);
  BEN_TRACE_LINE(86);
  int64_t scroll_y = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::or_else(ben::env_get(ben::String("BENUI_SCROLL_Y")), ben::String("0")))), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(88);
  if ((!screenshot_arg.empty())) {
    auto c = ui__canvas_new(win_w, win_h);
    auto ids = ui_main_window__qml_cairn_window(ctl, win_w, win_h, scroll_y);
    ui__render_tree_hovered(c, ids.tree, ben::String(""));
    (void)(ui__save_ppm(c, screenshot_arg));
    core_mount_browse__unmount_all();
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(96);
  auto is_shot = (!ben::or_else(ben::env_get(ben::String("BENUI_SCREENSHOT")), ben::String("")).empty());
  BEN_TRACE_LINE(98);
  if (ui__window_open_app(ben::String("Cairn"), ben::String("cairn"), true)) {
    auto init_w = ui__window_width();
    auto init_h = ui__window_height();
    if (((init_w >= static_cast<int64_t>(640LL)) && (init_h >= static_cast<int64_t>(480LL)))) {
      win_w = ben::move(init_w);
      win_h = ben::move(init_h);
    }
    auto canvas = ui__canvas_new(win_w, win_h);
    auto dirty = true;
    auto hovered = ben::String("");
    auto ids = ui_main_window__qml_cairn_window(ctl, win_w, win_h, scroll_y);
    while ((!ctl.should_quit)) {
      if (dirty) {
        ids = ui_main_window__qml_cairn_window(ctl, win_w, win_h, scroll_y);
        if (((ids.scroll_id >= static_cast<int64_t>(0LL)) && (ids.scroll_id < __ben_field_or_len(ids.tree.nodes)))) {
          if ((ids.tree.nodes[ids.scroll_id].kind == ben::String("scroll"))) {
            scroll_y = ids.tree.nodes[ids.scroll_id].value;
          }
        }
        ui__render_tree_hovered(canvas, ids.tree, hovered);
        (void)(ui__window_present(canvas));
        dirty = false;
      }
      int64_t ev = (-static_cast<int64_t>(1LL));
      if (is_shot) {
        ev = ui__window_wait_event();
      } else {
        ev = ui__window_wait_event_timeout(static_cast<int64_t>(250LL));
      }
      if ((ev < static_cast<int64_t>(0LL))) {
        if ((ev == (-static_cast<int64_t>(1LL)))) {
          ctl.should_quit = true;
        }
      } else {
        if ((ev == static_cast<int64_t>(1LL))) {
          auto act = ui__hit_test(ids.tree, ui__mouse_x(), ui__mouse_y());
          if ((!act.empty())) {
            bridge__cairn_bridge_dispatch(ctl, act);
            dirty = true;
          }
        } else {
          if ((ev == static_cast<int64_t>(2LL))) {
            auto nw = ui__window_width();
            auto nh = ui__window_height();
            if (((nw >= static_cast<int64_t>(640LL)) && (nh >= static_cast<int64_t>(480LL)))) {
              win_w = nw;
              win_h = nh;
              ui__canvas_resize(canvas, win_w, win_h);
              dirty = true;
            }
          } else {
            if ((ev == static_cast<int64_t>(3LL))) {
              scroll_y += ui__ui_scroll_dy();
              if ((scroll_y < static_cast<int64_t>(0LL))) {
                scroll_y = static_cast<int64_t>(0LL);
              }
              dirty = true;
            } else {
              if ((ev == static_cast<int64_t>(4LL))) {
                bridge__cairn_bridge_key_input(ctl, ui__key_code(), ui__key_char());
                dirty = true;
              } else {
                if ((ev == static_cast<int64_t>(5LL))) {
                  auto nhov = ui__hit_test(ids.tree, ui__mouse_x(), ui__mouse_y());
                  if ((nhov != hovered)) {
                    hovered = nhov;
                    dirty = true;
                  }
                }
              }
            }
          }
        }
      }
    }
    core_mount_browse__unmount_all();
  } else {
    ben::print((ben::String("cairn-ben: ") + ben::to_str(__ben_field_or_len(ctl.cfg.repos)) + ben::String(" repo(s), ") + ben::to_str(__ben_field_or_len(ctl.cfg.plans)) + ben::String(" plan(s)")));
  }
  BEN_TRACE_LINE(157);
  return static_cast<int64_t>(0LL);
}

