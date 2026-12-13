#include "ben_common.hpp"

ben::String core_paths__home_dir() {
  BEN_TRACE_FN("core_paths__home_dir", "src/core_paths.ben", 5);
  BEN_TRACE_LINE(6);
  return ben::or_else(ben::env_get(ben::String("HOME")), ben::String("/home/ben"));
}

ben::String core_paths__cairn_config_dir() {
  BEN_TRACE_FN("core_paths__cairn_config_dir", "src/core_paths.ben", 8);
  BEN_TRACE_LINE(9);
  auto ov = ben::or_else(ben::env_get(ben::String("CAIRN_CONFIG_DIR")), ben::String(""));
  BEN_TRACE_LINE(10);
  if ((!ov.empty())) {
    return ov;
  }
  BEN_TRACE_LINE(12);
  auto xdg = ben::or_else(ben::env_get(ben::String("XDG_CONFIG_HOME")), ben::String(""));
  BEN_TRACE_LINE(13);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/cairn"));
  }
  BEN_TRACE_LINE(15);
  return (ben::to_str(core_paths__home_dir()) + ben::String("/.config/cairn"));
}

ben::String core_paths__cairn_config_path() {
  BEN_TRACE_FN("core_paths__cairn_config_path", "src/core_paths.ben", 17);
  BEN_TRACE_LINE(18);
  auto ov = ben::or_else(ben::env_get(ben::String("CAIRN_CONFIG_DIR")), ben::String(""));
  BEN_TRACE_LINE(19);
  if ((!ov.empty())) {
    return (ben::to_str(ov) + ben::String("/config.json"));
  }
  BEN_TRACE_LINE(21);
  auto xdg = ben::or_else(ben::env_get(ben::String("XDG_CONFIG_HOME")), ben::String(""));
  BEN_TRACE_LINE(22);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/cairn/config.json"));
  }
  BEN_TRACE_LINE(24);
  return (ben::to_str(core_paths__home_dir()) + ben::String("/.config/cairn/config.json"));
}

ben::String core_paths__cairn_state_dir() {
  BEN_TRACE_FN("core_paths__cairn_state_dir", "src/core_paths.ben", 26);
  BEN_TRACE_LINE(27);
  auto ov = ben::or_else(ben::env_get(ben::String("CAIRN_STATE_DIR")), ben::String(""));
  BEN_TRACE_LINE(28);
  if ((!ov.empty())) {
    return ov;
  }
  BEN_TRACE_LINE(30);
  auto xdg = ben::or_else(ben::env_get(ben::String("XDG_STATE_HOME")), ben::String(""));
  BEN_TRACE_LINE(31);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/cairn"));
  }
  BEN_TRACE_LINE(33);
  return (ben::to_str(core_paths__home_dir()) + ben::String("/.local/state/cairn"));
}

ben::String core_paths__cairn_db_path() {
  BEN_TRACE_FN("core_paths__cairn_db_path", "src/core_paths.ben", 35);
  BEN_TRACE_LINE(36);
  auto ov = ben::or_else(ben::env_get(ben::String("CAIRN_STATE_DIR")), ben::String(""));
  BEN_TRACE_LINE(37);
  if ((!ov.empty())) {
    return (ben::to_str(ov) + ben::String("/cairn.db"));
  }
  BEN_TRACE_LINE(39);
  auto xdg = ben::or_else(ben::env_get(ben::String("XDG_STATE_HOME")), ben::String(""));
  BEN_TRACE_LINE(40);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/cairn/cairn.db"));
  }
  BEN_TRACE_LINE(42);
  return (ben::to_str(core_paths__home_dir()) + ben::String("/.local/state/cairn/cairn.db"));
}

ben::String core_paths__secrets_dir() {
  BEN_TRACE_FN("core_paths__secrets_dir", "src/core_paths.ben", 44);
  BEN_TRACE_LINE(45);
  return (ben::to_str(core_paths__cairn_state_dir()) + ben::String("/secrets"));
}

ben::String core_paths__runtime_dir() {
  BEN_TRACE_FN("core_paths__runtime_dir", "src/core_paths.ben", 47);
  BEN_TRACE_LINE(48);
  auto ov = ben::or_else(ben::env_get(ben::String("CAIRN_RUNTIME_DIR")), ben::String(""));
  BEN_TRACE_LINE(49);
  if ((!ov.empty())) {
    return ov;
  }
  BEN_TRACE_LINE(51);
  auto xdg = ben::or_else(ben::env_get(ben::String("XDG_RUNTIME_DIR")), ben::String(""));
  BEN_TRACE_LINE(52);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/cairn"));
  }
  BEN_TRACE_LINE(54);
  return ben::String("/tmp/cairn-runtime");
}

ben::String core_paths__live_dir() {
  BEN_TRACE_FN("core_paths__live_dir", "src/core_paths.ben", 56);
  BEN_TRACE_LINE(57);
  return (ben::to_str(core_paths__runtime_dir()) + ben::String("/live"));
}

ben::String core_paths__mounts_dir() {
  BEN_TRACE_FN("core_paths__mounts_dir", "src/core_paths.ben", 59);
  BEN_TRACE_LINE(60);
  return (ben::to_str(core_paths__runtime_dir()) + ben::String("/mounts"));
}

ben::String core_paths__systemd_user_dir() {
  BEN_TRACE_FN("core_paths__systemd_user_dir", "src/core_paths.ben", 62);
  BEN_TRACE_LINE(63);
  auto ov = ben::or_else(ben::env_get(ben::String("CAIRN_SYSTEMD_DIR")), ben::String(""));
  BEN_TRACE_LINE(64);
  if ((!ov.empty())) {
    return ov;
  }
  BEN_TRACE_LINE(66);
  auto xdg = ben::or_else(ben::env_get(ben::String("XDG_CONFIG_HOME")), ben::String(""));
  BEN_TRACE_LINE(67);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/systemd/user"));
  }
  BEN_TRACE_LINE(69);
  return (ben::to_str(core_paths__home_dir()) + ben::String("/.config/systemd/user"));
}

ben::String core_paths__restic_cache_dir() {
  BEN_TRACE_FN("core_paths__restic_cache_dir", "src/core_paths.ben", 71);
  BEN_TRACE_LINE(72);
  auto xdg = ben::or_else(ben::env_get(ben::String("XDG_CACHE_HOME")), ben::String(""));
  BEN_TRACE_LINE(73);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/cairn/restic"));
  }
  BEN_TRACE_LINE(75);
  return (ben::to_str(core_paths__home_dir()) + ben::String("/.cache/cairn/restic"));
}

ben::String core_paths__hearth_settings_file() {
  BEN_TRACE_FN("core_paths__hearth_settings_file", "src/core_paths.ben", 77);
  BEN_TRACE_LINE(78);
  auto xdg = ben::or_else(ben::env_get(ben::String("XDG_CONFIG_HOME")), ben::String(""));
  BEN_TRACE_LINE(79);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/hearth/settings.json"));
  }
  BEN_TRACE_LINE(81);
  return (ben::to_str(core_paths__home_dir()) + ben::String("/.config/hearth/settings.json"));
}

ben::String core_paths__hearth_accounts_dir() {
  BEN_TRACE_FN("core_paths__hearth_accounts_dir", "src/core_paths.ben", 83);
  BEN_TRACE_LINE(84);
  auto xdg = ben::or_else(ben::env_get(ben::String("XDG_CONFIG_HOME")), ben::String(""));
  BEN_TRACE_LINE(85);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/hearth/accounts"));
  }
  BEN_TRACE_LINE(87);
  return (ben::to_str(core_paths__home_dir()) + ben::String("/.config/hearth/accounts"));
}

void core_paths__ensure_parent(const ben::String& path) {
  BEN_TRACE_FN("core_paths__ensure_parent", "src/core_paths.ben", 89);
  BEN_TRACE_LINE(90);
  auto p = fs__parent_dir(path);
  BEN_TRACE_LINE(91);
  if ((!p.empty())) {
    (void)(fs__mkdir_p(p));
  }
}

