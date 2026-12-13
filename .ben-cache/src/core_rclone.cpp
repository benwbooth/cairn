#include "ben_common.hpp"

ben::String core_rclone__rclone_binary(const ben::String& override_bin) {
  BEN_TRACE_FN("core_rclone__rclone_binary", "src/core_rclone.ben", 28);
  BEN_TRACE_LINE(29);
  if ((!override_bin.trim().empty())) {
    return override_bin.trim();
  }
  BEN_TRACE_LINE(31);
  auto ev = ben::or_else(ben::env_get(ben::String("CAIRN_RCLONE")), ben::String(""));
  BEN_TRACE_LINE(32);
  if ((!ev.trim().empty())) {
    return ev.trim();
  }
  BEN_TRACE_LINE(34);
  auto w = process__which(ben::String("rclone"));
  BEN_TRACE_LINE(35);
  if ((!w.empty())) {
    return w;
  }
  BEN_TRACE_LINE(37);
  if (fs__path_exists(ben::String("/run/current-system/sw/bin/rclone"))) {
    return ben::String("/run/current-system/sw/bin/rclone");
  }
  BEN_TRACE_LINE(39);
  return ben::String("rclone");
}

ben::String core_rclone__rclone_version(const ben::String& override_bin) {
  BEN_TRACE_FN("core_rclone__rclone_version", "src/core_rclone.ben", 41);
  BEN_TRACE_LINE(42);
  auto r = process__run_cmd(core_rclone__rclone_binary(override_bin), [&]() { auto _v0 = ben::String("version"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(43);
  if ((!static_cast<bool>(r))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(45);
  auto lines = ben::str_split(ben::or_else(r, ben::String("")), ben::String("\n"));
  BEN_TRACE_LINE(46);
  if (lines.empty()) {
    return ben::String("");
  }
  BEN_TRACE_LINE(48);
  return ben::get_idx<0>(lines).trim();
}

bool core_rclone__hearth_available() {
  BEN_TRACE_FN("core_rclone__hearth_available", "src/core_rclone.ben", 50);
  BEN_TRACE_LINE(51);
  auto dbus = ben::or_else(ben::env_get(ben::String("DBUS_SESSION_BUS_ADDRESS")), ben::String(""));
  BEN_TRACE_LINE(52);
  if ((dbus == ben::String("disabled:"))) {
    return false;
  }
  BEN_TRACE_LINE(54);
  if ((!process__which(ben::String("hearth-ipc")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(56);
  auto r = process__run_cmd(ben::String("gdbus"), ben::make_arr_or_tup(ben::String("call"), ben::String("--session"), ben::String("--dest"), ben::String("org.freedesktop.DBus"), ben::String("--object-path"), ben::String("/org/freedesktop/DBus"), ben::String("--method"), ben::String("org.freedesktop.DBus.NameHasOwner"), ben::String("io.github.benwbooth.Accounts")));
  BEN_TRACE_LINE(57);
  if ((static_cast<bool>(r) && ben::contains_any(ben::or_else(r, ben::String("")), ben::String("true")))) {
    return true;
  }
  BEN_TRACE_LINE(59);
  return false;
}

bool core_rclone__open_hearth_cloud_drives(const ben::String& arg) {
  BEN_TRACE_FN("core_rclone__open_hearth_cloud_drives", "src/core_rclone.ben", 61);
  BEN_TRACE_LINE(62);
  if ((!process__which(ben::String("hearth-ipc")).empty())) {
    auto r = process__run_cmd(ben::String("hearth-ipc"), ben::make_arr_or_tup(ben::String("call"), ben::String("settings"), ben::String("open"), (ben::String("accounts:") + ben::to_str(arg))));
    if (static_cast<bool>(r)) {
      return true;
    }
  }
  BEN_TRACE_LINE(66);
  auto r2 = process__run_cmd(ben::String("gdbus"), ben::make_arr_or_tup(ben::String("call"), ben::String("--session"), ben::String("--dest"), ben::String("io.github.benwbooth.Accounts"), ben::String("--object-path"), ben::String("/io/github/benwbooth/Accounts"), ben::String("--method"), ben::String("io.github.benwbooth.Accounts1.OpenSettings"), arg));
  BEN_TRACE_LINE(67);
  return static_cast<bool>(r2);
}

ben::String core_rclone___remote_title(const ben::String& rtype) {
  BEN_TRACE_FN("core_rclone___remote_title", "src/core_rclone.ben", 69);
  BEN_TRACE_LINE(70);
  return [&]() -> ben::String { auto __m = (rtype); if (__m == ben::String("drive")) { return ben::String("Google Drive");
} else if (__m == ben::String("onedrive")) { return ben::String("OneDrive");
} else if (__m == ben::String("dropbox")) { return ben::String("Dropbox");
} else if (__m == ben::String("b2")) { return ben::String("Backblaze B2");
} else if (__m == ben::String("s3")) { return ben::String("Amazon S3");
} else if (__m == ben::String("sftp")) { return ben::String("SFTP");
} else if (__m == ben::String("webdav")) { return ben::String("WebDAV");
} else if (__m == ben::String("box")) { return ben::String("Box");
} else if (__m == ben::String("pcloud")) { return ben::String("pCloud");
} else if (__m == ben::String("mega")) { return ben::String("MEGA");
} else if (__m == ben::String("iclouddrive")) { return ben::String("iCloud Drive");
} else { return rtype;
} }();
}

bool core_rclone___needs_bucket(const ben::String& rtype) {
  BEN_TRACE_FN("core_rclone___needs_bucket", "src/core_rclone.ben", 84);
  BEN_TRACE_LINE(85);
  return ((((rtype == ben::String("s3")) || (rtype == ben::String("b2"))) || (rtype == ben::String("google cloud storage"))) || (rtype == ben::String("swift")));
}

RcloneOverview core_rclone__list_remotes(const ben::String& override_bin) {
  BEN_TRACE_FN("core_rclone__list_remotes", "src/core_rclone.ben", 87);
  BEN_TRACE_LINE(88);
  auto ver = core_rclone__rclone_version(override_bin);
  BEN_TRACE_LINE(89);
  auto avail = (!ver.empty());
  BEN_TRACE_LINE(90);
  ben::Array<RcloneRemote> remotes;
  BEN_TRACE_LINE(91);
  if (avail) {
    auto r = process__run_cmd(core_rclone__rclone_binary(override_bin), ben::make_arr_or_tup(ben::String("config"), ben::String("dump")));
    if (static_cast<bool>(r)) {
      auto raw = ben::or_else(r, ben::String("")).trim();
      { auto __ben_iter = core_util__json_object_entries(raw);
      for (const auto& ent : __ben_iter) {
        if ((__ben_field_or_len(ent) < static_cast<int64_t>(2LL))) {
          continue;
        }
        auto rname = ben::get_idx<0>(ent);
        auto fields = core_util__json_object_entries(ben::get_idx<1>(ent));
        auto rtype = core_util__val_as_str(core_util__entry_lookup(fields, ben::String("type")), ben::String("remote"));
        auto sum = rtype;
        { auto __ben_iter = ben::make_arr_or_tup(ben::String("provider"), ben::String("host"), ben::String("user"), ben::String("endpoint"), ben::String("region"), ben::String("account"), ben::String("email"));
        for (const auto& k : __ben_iter) {
          auto v = core_util__val_as_str(core_util__entry_lookup(fields, k), ben::String(""));
          if ((!v.empty())) {
            sum = v;
            break;
          }
        } }
        auto ico = ben::String("folder-cloud|network-server");
        if ((rtype == ben::String("drive"))) {
          ico = ben::String("folder-gdrive|folder-cloud");
        }
        remotes.push_back(RcloneRemote{rname, rtype, core_rclone___remote_title(rtype), sum, ico, core_rclone___needs_bucket(rtype)});
      } }
    }
  }
  BEN_TRACE_LINE(118);
  return RcloneOverview{ben::move(avail), ben::move(ver), core_rclone__hearth_available(), ben::move(remotes)};
}

ben::Result<ben::Array<ben::String>, ProcessError> core_rclone__list_dirs(const ben::String& override_bin, const ben::String& remote, const ben::String& path) {
  BEN_TRACE_FN("core_rclone__list_dirs", "src/core_rclone.ben", 125);
  BEN_TRACE_LINE(126);
  auto spec = (ben::to_str(remote) + ben::String(":"));
  BEN_TRACE_LINE(127);
  auto clean = path.trim();
  BEN_TRACE_LINE(128);
  if ((!clean.empty())) {
    spec = (ben::to_str(remote) + ben::String(":") + ben::to_str(clean));
  }
  BEN_TRACE_LINE(130);
  auto __try_raw = process__run_cmd(core_rclone__rclone_binary(override_bin), ben::make_arr_or_tup(ben::String("lsjson"), ben::String("--dirs-only"), ben::move(spec)));
  if (!__try_raw) return __ben_try_err(__try_raw.error());
  auto raw = ben::move(*__try_raw);
  BEN_TRACE_LINE(131);
  ben::Array<ben::String> dirs;
  BEN_TRACE_LINE(132);
  { auto __ben_iter = core_util__json_array_items(raw);
  for (const auto& item : __ben_iter) {
    auto es = core_util__json_object_entries(item);
    auto nm = core_util__val_as_str(core_util__entry_lookup(es, ben::String("Name")), ben::String(""));
    if ((!nm.empty())) {
      dirs.push_back(nm);
    }
  } }
  BEN_TRACE_LINE(137);
  return dirs;
}

ben::Result<ben::String, ProcessError> core_rclone__test_remote(const ben::String& override_bin, const ben::String& remote) {
  BEN_TRACE_FN("core_rclone__test_remote", "src/core_rclone.ben", 139);
  BEN_TRACE_LINE(140);
  auto raw = process__run_cmd(core_rclone__rclone_binary(override_bin), ben::make_arr_or_tup(ben::String("about"), (ben::to_str(remote) + ben::String(":"))));
  BEN_TRACE_LINE(141);
  if (static_cast<bool>(raw)) {
    auto t = ben::or_else(raw, ben::String("")).trim();
    if ((!t.empty())) {
      return t;
    }
  }
  BEN_TRACE_LINE(145);
  (void)((process__run_cmd(core_rclone__rclone_binary(override_bin), ben::make_arr_or_tup(ben::String("lsd"), (ben::to_str(remote) + ben::String(":"))))).unwrap());
  BEN_TRACE_LINE(146);
  return (ben::String("Connected to ") + ben::to_str(remote) + ben::String(":"));
}

ben::Array<HearthGoogleAccount> core_rclone__list_hearth_google_accounts() {
  BEN_TRACE_FN("core_rclone__list_hearth_google_accounts", "src/core_rclone.ben", 148);
  BEN_TRACE_LINE(149);
  ben::Array<HearthGoogleAccount> out;
  BEN_TRACE_LINE(150);
  auto dir = core_paths__hearth_accounts_dir();
  BEN_TRACE_LINE(151);
  if ((!fs__path_exists(dir))) {
    return out;
  }
  BEN_TRACE_LINE(153);
  { auto __ben_iter = fs__list_dir(dir);
  for (const auto& f : __ben_iter) {
    if ((!ben::str_ends_with(f, ben::String(".json")))) {
      continue;
    }
    auto raw = ben::or_else(fs__read_text((ben::to_str(dir) + ben::String("/") + ben::to_str(f))), ben::String(""));
    auto es = core_util__json_object_entries(raw);
    auto prov = core_util__val_as_str(core_util__entry_lookup(es, ben::String("provider")), ben::String(""));
    if ((prov == ben::String("google"))) {
      auto id = core_util__val_as_str(core_util__entry_lookup(es, ben::String("id")), string__replace(f, ben::make_arr_or_tup(ben::String(".json"), ben::String(""))));
      auto email = core_util__val_as_str(core_util__entry_lookup(es, ben::String("email")), ben::String(""));
      auto name = core_util__val_as_str(core_util__entry_lookup(es, ben::String("name")), email);
      if ((!id.empty())) {
        out.push_back(HearthGoogleAccount{id, email, name});
      }
    }
  } }
  BEN_TRACE_LINE(165);
  return out;
}

ben::String core_rclone__human_bytes(int64_t b) {
  BEN_TRACE_FN("core_rclone__human_bytes", "src/core_rclone.ben", 167);
  BEN_TRACE_LINE(168);
  return core_util__human_bytes(b);
}

