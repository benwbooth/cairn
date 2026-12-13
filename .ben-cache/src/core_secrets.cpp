#include "ben_common.hpp"

bool core_secrets___keyring_disabled() {
  BEN_TRACE_FN("core_secrets___keyring_disabled", "src/core_secrets.ben", 12);
  BEN_TRACE_LINE(13);
  if ((!ben::or_else(ben::env_get(ben::String("CAIRN_NO_KEYRING")), ben::String("")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(15);
  auto dbus = ben::or_else(ben::env_get(ben::String("DBUS_SESSION_BUS_ADDRESS")), ben::String(""));
  BEN_TRACE_LINE(16);
  return (dbus == ben::String("disabled:"));
}

ben::String core_secrets___fallback_path(const ben::String& repo_id) {
  BEN_TRACE_FN("core_secrets___fallback_path", "src/core_secrets.ben", 18);
  BEN_TRACE_LINE(19);
  return (ben::to_str(core_paths__secrets_dir()) + ben::String("/") + ben::to_str(repo_id) + ben::String(".key"));
}

ben::String core_secrets___read_fallback(const ben::String& repo_id) {
  BEN_TRACE_FN("core_secrets___read_fallback", "src/core_secrets.ben", 21);
  BEN_TRACE_LINE(22);
  auto p = core_secrets___fallback_path(repo_id);
  BEN_TRACE_LINE(23);
  if ((!fs__path_exists(p))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(25);
  return ben::or_else(fs__read_text(p), ben::String("")).trim();
}

bool core_secrets___write_fallback(const ben::String& repo_id, const ben::String& pw) {
  BEN_TRACE_FN("core_secrets___write_fallback", "src/core_secrets.ben", 27);
  BEN_TRACE_LINE(28);
  auto dir = core_paths__secrets_dir();
  BEN_TRACE_LINE(29);
  (void)(fs__mkdir_p(dir));
  BEN_TRACE_LINE(30);
  (void)(fs__chmod(dir, static_cast<int64_t>(448LL)));
  BEN_TRACE_LINE(31);
  auto p = core_secrets___fallback_path(repo_id);
  BEN_TRACE_LINE(32);
  auto w = fs__write_file_mode(p, pw, static_cast<int64_t>(384LL));
  BEN_TRACE_LINE(33);
  return static_cast<bool>(w);
}

void core_secrets___delete_fallback(const ben::String& repo_id) {
  BEN_TRACE_FN("core_secrets___delete_fallback", "src/core_secrets.ben", 35);
  BEN_TRACE_LINE(36);
  auto p = core_secrets___fallback_path(repo_id);
  BEN_TRACE_LINE(37);
  if (fs__path_exists(p)) {
    (void)(fs__remove_file(p));
  }
}

bool core_secrets___secret_tool_available() {
  BEN_TRACE_FN("core_secrets___secret_tool_available", "src/core_secrets.ben", 40);
  BEN_TRACE_LINE(41);
  if (core_secrets___keyring_disabled()) {
    return false;
  }
  BEN_TRACE_LINE(43);
  return (!process__which(ben::String("secret-tool")).empty());
}

bool core_secrets__save_password(const ben::String& repo_id, const ben::String& label, const ben::String& password) {
  BEN_TRACE_FN("core_secrets__save_password", "src/core_secrets.ben", 45);
  BEN_TRACE_LINE(46);
  if (password.empty()) {
    return false;
  }
  BEN_TRACE_LINE(48);
  if (core_secrets___secret_tool_available()) {
    auto cmd = (ben::String("printf '%s' ") + ben::to_str(core_util__shell_quote(password)) + ben::String(" | secret-tool store --label=") + ben::to_str(core_util__shell_quote((ben::String("Cairn repository: ") + ben::to_str(label)))) + ben::String(" service cairn repo ") + ben::to_str(core_util__shell_quote(repo_id)) + ben::String(" 2>/dev/null"));
    auto r = process__run_sh(cmd);
    if (static_cast<bool>(r)) {
      core_secrets___delete_fallback(repo_id);
      return true;
    }
  }
  BEN_TRACE_LINE(54);
  return core_secrets___write_fallback(repo_id, password);
}

ben::String core_secrets__get_password(const Repo& repo) {
  BEN_TRACE_FN("core_secrets__get_password", "src/core_secrets.ben", 56);
  BEN_TRACE_LINE(57);
  if ((repo.password_source == ben::String("file"))) {
    auto pf = repo.password_file.trim();
    if ((pf.empty() || (!fs__path_exists(pf)))) {
      return ben::String("");
    }
    return ben::or_else(fs__read_text(pf), ben::String("")).trim();
  }
  BEN_TRACE_LINE(62);
  if ((repo.password_source == ben::String("env"))) {
    return ben::or_else(ben::env_get(ben::String("RESTIC_PASSWORD")), ben::String(""));
  }
  BEN_TRACE_LINE(64);
  if (core_secrets___secret_tool_available()) {
    auto r = process__run_cmd(ben::String("secret-tool"), ben::make_arr_or_tup(ben::String("lookup"), ben::String("service"), ben::String("cairn"), ben::String("repo"), repo.id));
    if (static_cast<bool>(r)) {
      auto pw = ben::or_else(r, ben::String("")).trim();
      if ((!pw.empty())) {
        return pw;
      }
    }
  }
  BEN_TRACE_LINE(70);
  return core_secrets___read_fallback(repo.id);
}

bool core_secrets__has_password(const Repo& repo) {
  BEN_TRACE_FN("core_secrets__has_password", "src/core_secrets.ben", 72);
  BEN_TRACE_LINE(73);
  return (!core_secrets__get_password(repo).empty());
}

void core_secrets__delete_password(const ben::String& repo_id) {
  BEN_TRACE_FN("core_secrets__delete_password", "src/core_secrets.ben", 75);
  BEN_TRACE_LINE(76);
  if (core_secrets___secret_tool_available()) {
    (void)(process__run_cmd(ben::String("secret-tool"), ben::make_arr_or_tup(ben::String("clear"), ben::String("service"), ben::String("cairn"), ben::String("repo"), repo_id)));
  }
  BEN_TRACE_LINE(78);
  core_secrets___delete_fallback(repo_id);
}

ben::String core_secrets__generate_password() {
  BEN_TRACE_FN("core_secrets__generate_password", "src/core_secrets.ben", 80);
  BEN_TRACE_LINE(82);
  auto alphabet = ben::String("ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789-_!");
  BEN_TRACE_LINE(83);
  auto alen = __ben_field_or_len(alphabet);
  BEN_TRACE_LINE(84);
  auto out = ben::String("");
  BEN_TRACE_LINE(85);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_open = ben::ffi_dlsym(h, ben::String("open"));
    auto fn_read = ben::ffi_dlsym(h, ben::String("read"));
    auto fn_close = ben::ffi_dlsym(h, ben::String("close"));
    auto fd = ben::ffi_call3(fn_open, ben::ffi_cstr(ben::String("/dev/urandom")), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
    if ((fd >= static_cast<int64_t>(0LL))) {
      auto buf = ben::ffi_alloc(static_cast<int64_t>(32LL));
      auto n = ben::ffi_call3(fn_read, fd, buf, static_cast<int64_t>(24LL));
      (void)(ben::ffi_call1(fn_close, fd));
      int64_t i = static_cast<int64_t>(0LL);
      while ((i < n)) {
        auto b = ben::ffi_read_u8(buf, i);
        auto idx = (b % alen);
        out += ben::str_from_byte(ben::str_byte_at(alphabet, idx));
        i += static_cast<int64_t>(1LL);
      }
      ben::ffi_free(buf);
    }
  }
  BEN_TRACE_LINE(102);
  if ((__ben_field_or_len(out) < static_cast<int64_t>(16LL))) {
    out = (ben::String("Cairn-") + ben::to_str(core_util__now_ms()) + ben::String("-BackupKey!"));
  }
  BEN_TRACE_LINE(104);
  return out;
}

