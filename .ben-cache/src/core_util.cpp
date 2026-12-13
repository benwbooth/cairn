#include "ben_common.hpp"

int64_t core_util__now_secs() {
  BEN_TRACE_FN("core_util__now_secs", "src/core_util.ben", 6);
  BEN_TRACE_LINE(7);
  return ben::time_unix_secs();
}

int64_t core_util__now_ms() {
  BEN_TRACE_FN("core_util__now_ms", "src/core_util.ben", 9);
  BEN_TRACE_LINE(10);
  return ben::time_unix_millis();
}

bool core_util___is_ws(int64_t b) {
  BEN_TRACE_FN("core_util___is_ws", "src/core_util.ben", 12);
  BEN_TRACE_LINE(13);
  return ((((b == static_cast<int64_t>(32LL)) || (b == static_cast<int64_t>(9LL))) || (b == static_cast<int64_t>(10LL))) || (b == static_cast<int64_t>(13LL)));
}

int64_t core_util___skip_ws(const ben::String& raw, int64_t start) {
  BEN_TRACE_FN("core_util___skip_ws", "src/core_util.ben", 15);
  BEN_TRACE_LINE(16);
  auto n = __ben_field_or_len(raw);
  BEN_TRACE_LINE(17);
  auto i = start;
  BEN_TRACE_LINE(18);
  while (((i < n) && core_util___is_ws(ben::str_byte_at(raw, i)))) {
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(20);
  return i;
}

int64_t core_util___scan_json_string(const ben::String& raw, int64_t start) {
  BEN_TRACE_FN("core_util___scan_json_string", "src/core_util.ben", 22);
  BEN_TRACE_LINE(23);
  auto n = __ben_field_or_len(raw);
  BEN_TRACE_LINE(24);
  auto i = (start + static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(25);
  while ((i < n)) {
    auto b = ben::str_byte_at(raw, i);
    if ((b == static_cast<int64_t>(92LL))) {
      i += static_cast<int64_t>(2LL);
      continue;
    }
    if ((b == static_cast<int64_t>(34LL))) {
      return (i + static_cast<int64_t>(1LL));
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(33);
  return n;
}

ben::String core_util__unescape_json_string(const ben::String& quoted) {
  BEN_TRACE_FN("core_util__unescape_json_string", "src/core_util.ben", 35);
  BEN_TRACE_LINE(36);
  if ((__ben_field_or_len(quoted) < static_cast<int64_t>(2LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(38);
  auto n = (__ben_field_or_len(quoted) - static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(39);
  auto out = ben::String("");
  BEN_TRACE_LINE(40);
  int64_t i = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(41);
  while ((i < n)) {
    auto b = ben::str_byte_at(quoted, i);
    if (((b == static_cast<int64_t>(92LL)) && ((i + static_cast<int64_t>(1LL)) < n))) {
      i += static_cast<int64_t>(1LL);
      auto c = ben::str_byte_at(quoted, i);
      if ((c == static_cast<int64_t>(110LL))) {
        out += ben::String("\n");
      } else {
        if ((c == static_cast<int64_t>(114LL))) {
          out += ben::String("\r");
        } else {
          if ((c == static_cast<int64_t>(116LL))) {
            out += ben::String("\t");
          } else {
            out += ben::str_from_byte(c);
          }
        }
      }
    } else {
      out += ben::str_from_byte(b);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(57);
  return out;
}

int64_t core_util___scan_json_value(const ben::String& raw, int64_t start) {
  BEN_TRACE_FN("core_util___scan_json_value", "src/core_util.ben", 59);
  BEN_TRACE_LINE(60);
  auto n = __ben_field_or_len(raw);
  BEN_TRACE_LINE(61);
  if ((start >= n)) {
    return start;
  }
  BEN_TRACE_LINE(63);
  auto b = ben::str_byte_at(raw, start);
  BEN_TRACE_LINE(64);
  if ((b == static_cast<int64_t>(34LL))) {
    return core_util___scan_json_string(raw, start);
  }
  BEN_TRACE_LINE(66);
  if (((b == static_cast<int64_t>(123LL)) || (b == static_cast<int64_t>(91LL)))) {
    int64_t depth = static_cast<int64_t>(1LL);
    auto i = (start + static_cast<int64_t>(1LL));
    while (((i < n) && (depth > static_cast<int64_t>(0LL)))) {
      auto c = ben::str_byte_at(raw, i);
      if ((c == static_cast<int64_t>(34LL))) {
        i = core_util___scan_json_string(raw, i);
        continue;
      }
      if (((c == static_cast<int64_t>(123LL)) || (c == static_cast<int64_t>(91LL)))) {
        depth += static_cast<int64_t>(1LL);
      } else {
        if (((c == static_cast<int64_t>(125LL)) || (c == static_cast<int64_t>(93LL)))) {
          depth -= static_cast<int64_t>(1LL);
        }
      }
      i += static_cast<int64_t>(1LL);
    }
    return i;
  }
  BEN_TRACE_LINE(80);
  auto i = start;
  BEN_TRACE_LINE(81);
  while ((i < n)) {
    auto c = ben::str_byte_at(raw, i);
    if (((((c == static_cast<int64_t>(44LL)) || (c == static_cast<int64_t>(125LL))) || (c == static_cast<int64_t>(93LL))) || core_util___is_ws(c))) {
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(86);
  return i;
}

ben::Array<ben::Array<ben::String>> core_util__json_object_entries(const ben::String& obj_raw) {
  BEN_TRACE_FN("core_util__json_object_entries", "src/core_util.ben", 88);
  BEN_TRACE_LINE(89);
  ben::Array<ben::Array<ben::String>> entries;
  BEN_TRACE_LINE(90);
  auto t = obj_raw.trim();
  BEN_TRACE_LINE(91);
  if (((__ben_field_or_len(t) < static_cast<int64_t>(2LL)) || (ben::str_byte_at(t, static_cast<int64_t>(0LL)) != static_cast<int64_t>(123LL)))) {
    return entries;
  }
  BEN_TRACE_LINE(93);
  auto n = __ben_field_or_len(t);
  BEN_TRACE_LINE(94);
  auto i = core_util___skip_ws(t, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(95);
  while ((i < n)) {
    i = core_util___skip_ws(t, i);
    if (((i >= n) || (ben::str_byte_at(t, i) == static_cast<int64_t>(125LL)))) {
      break;
    }
    if ((ben::str_byte_at(t, i) == static_cast<int64_t>(44LL))) {
      i += static_cast<int64_t>(1LL);
      continue;
    }
    if ((ben::str_byte_at(t, i) != static_cast<int64_t>(34LL))) {
      break;
    }
    auto k_end = core_util___scan_json_string(t, i);
    auto key = core_util__unescape_json_string(ben::ben_slice(t, i, k_end));
    i = core_util___skip_ws(t, k_end);
    if (((i >= n) || (ben::str_byte_at(t, i) != static_cast<int64_t>(58LL)))) {
      break;
    }
    i = core_util___skip_ws(t, (i + static_cast<int64_t>(1LL)));
    auto v_end = core_util___scan_json_value(t, i);
    auto val = ben::ben_slice(t, i, v_end);
    entries.push_back(ben::make_arr_or_tup(key, val));
    i = v_end;
  }
  BEN_TRACE_LINE(114);
  return entries;
}

ben::Array<ben::String> core_util__json_array_items(const ben::String& arr_raw) {
  BEN_TRACE_FN("core_util__json_array_items", "src/core_util.ben", 116);
  BEN_TRACE_LINE(117);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(118);
  auto t = arr_raw.trim();
  BEN_TRACE_LINE(119);
  if (((__ben_field_or_len(t) < static_cast<int64_t>(2LL)) || (ben::str_byte_at(t, static_cast<int64_t>(0LL)) != static_cast<int64_t>(91LL)))) {
    return out;
  }
  BEN_TRACE_LINE(121);
  auto n = __ben_field_or_len(t);
  BEN_TRACE_LINE(122);
  auto i = core_util___skip_ws(t, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(123);
  while ((i < n)) {
    i = core_util___skip_ws(t, i);
    if (((i >= n) || (ben::str_byte_at(t, i) == static_cast<int64_t>(93LL)))) {
      break;
    }
    if ((ben::str_byte_at(t, i) == static_cast<int64_t>(44LL))) {
      i += static_cast<int64_t>(1LL);
      continue;
    }
    auto v_end = core_util___scan_json_value(t, i);
    if ((v_end <= i)) {
      break;
    }
    out.push_back(ben::ben_slice(t, i, v_end));
    i = v_end;
  }
  BEN_TRACE_LINE(135);
  return out;
}

ben::Array<ben::String> core_util__json_array_strings(const ben::String& arr_raw) {
  BEN_TRACE_FN("core_util__json_array_strings", "src/core_util.ben", 137);
  BEN_TRACE_LINE(138);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(139);
  { auto __ben_iter = core_util__json_array_items(arr_raw);
  for (const auto& item : __ben_iter) {
    auto t = item.trim();
    if (((__ben_field_or_len(t) >= static_cast<int64_t>(2LL)) && (ben::str_byte_at(t, static_cast<int64_t>(0LL)) == static_cast<int64_t>(34LL)))) {
      out.push_back(core_util__unescape_json_string(t));
    }
  } }
  BEN_TRACE_LINE(143);
  return out;
}

ben::String core_util__entry_lookup(const ben::Array<ben::Array<ben::String>>& entries, const ben::String& key) {
  BEN_TRACE_FN("core_util__entry_lookup", "src/core_util.ben", 145);
  BEN_TRACE_LINE(146);
  { auto __ben_iter = entries;
  for (const auto& e : __ben_iter) {
    if (((__ben_field_or_len(e) >= static_cast<int64_t>(2LL)) && (ben::get_idx<0>(e) == key))) {
      return ben::get_idx<1>(e);
    }
  } }
  BEN_TRACE_LINE(149);
  return ben::String("");
}

bool core_util__entry_has(const ben::Array<ben::Array<ben::String>>& entries, const ben::String& key) {
  BEN_TRACE_FN("core_util__entry_has", "src/core_util.ben", 151);
  BEN_TRACE_LINE(152);
  { auto __ben_iter = entries;
  for (const auto& e : __ben_iter) {
    if (((__ben_field_or_len(e) >= static_cast<int64_t>(2LL)) && (ben::get_idx<0>(e) == key))) {
      return true;
    }
  } }
  BEN_TRACE_LINE(155);
  return false;
}

ben::String core_util__val_as_str(const ben::String& raw_val, const ben::String& def_val) {
  BEN_TRACE_FN("core_util__val_as_str", "src/core_util.ben", 157);
  BEN_TRACE_LINE(158);
  auto t = raw_val.trim();
  BEN_TRACE_LINE(159);
  if (((__ben_field_or_len(t) >= static_cast<int64_t>(2LL)) && (ben::str_byte_at(t, static_cast<int64_t>(0LL)) == static_cast<int64_t>(34LL)))) {
    return core_util__unescape_json_string(t);
  }
  BEN_TRACE_LINE(161);
  return def_val;
}

int64_t core_util__val_as_i64(const ben::String& raw_val, int64_t def_val) {
  BEN_TRACE_FN("core_util__val_as_i64", "src/core_util.ben", 163);
  BEN_TRACE_LINE(164);
  auto t = raw_val.trim();
  BEN_TRACE_LINE(165);
  if (t.empty()) {
    return def_val;
  }
  BEN_TRACE_LINE(167);
  if (ben::contains_any(t, ben::String("."))) {
    auto parts = ben::str_split(t, ben::String("."));
    return ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::get_idx<0>(parts))), def_val);
  }
  BEN_TRACE_LINE(170);
  return ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(t)), def_val);
}

int64_t core_util__val_as_pct_hundredths(const ben::String& raw_val) {
  BEN_TRACE_FN("core_util__val_as_pct_hundredths", "src/core_util.ben", 172);
  BEN_TRACE_LINE(174);
  auto t = raw_val.trim();
  BEN_TRACE_LINE(175);
  if (t.empty()) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(177);
  if ((!ben::contains_any(t, ben::String(".")))) {
    auto v = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(t)), static_cast<int64_t>(0LL));
    if ((v <= static_cast<int64_t>(1LL))) {
      return (v * static_cast<int64_t>(100LL));
    }
    return v;
  }
  BEN_TRACE_LINE(182);
  auto parts = ben::str_split(t, ben::String("."));
  BEN_TRACE_LINE(183);
  auto whole = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::get_idx<0>(parts))), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(184);
  if ((whole >= static_cast<int64_t>(1LL))) {
    return static_cast<int64_t>(100LL);
  }
  BEN_TRACE_LINE(186);
  auto frac_s = ben::String("");
  BEN_TRACE_LINE(187);
  if ((__ben_field_or_len(parts) > static_cast<int64_t>(1LL))) {
    frac_s = ben::get_idx<1>(parts);
  }
  BEN_TRACE_LINE(189);
  if ((__ben_field_or_len(frac_s) == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(191);
  if ((__ben_field_or_len(frac_s) == static_cast<int64_t>(1LL))) {
    return (ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(frac_s)), static_cast<int64_t>(0LL)) * static_cast<int64_t>(10LL));
  }
  BEN_TRACE_LINE(193);
  return ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::ben_slice(frac_s, static_cast<int64_t>(0LL), static_cast<int64_t>(2LL)))), static_cast<int64_t>(0LL));
}

bool core_util__val_as_bool(const ben::String& raw_val, bool def_val) {
  BEN_TRACE_FN("core_util__val_as_bool", "src/core_util.ben", 195);
  BEN_TRACE_LINE(196);
  auto t = raw_val.trim();
  BEN_TRACE_LINE(197);
  if ((t == ben::String("true"))) {
    return true;
  }
  BEN_TRACE_LINE(199);
  if ((t == ben::String("false"))) {
    return false;
  }
  BEN_TRACE_LINE(201);
  return def_val;
}

ben::String core_util__json_str_arr(const ben::Array<ben::String>& xs) {
  BEN_TRACE_FN("core_util__json_str_arr", "src/core_util.ben", 203);
  BEN_TRACE_LINE(204);
  ben::Array<ben::String> q;
  BEN_TRACE_LINE(205);
  { auto __ben_iter = xs;
  for (const auto& x : __ben_iter) {
    q.push_back(json__quote(x));
  } }
  BEN_TRACE_LINE(207);
  return json__arr(q);
}

ben::String core_util__slugify(const ben::String& s) {
  BEN_TRACE_FN("core_util__slugify", "src/core_util.ben", 209);
  BEN_TRACE_LINE(210);
  auto low = string__to_ascii_lower(s);
  BEN_TRACE_LINE(211);
  auto out = ben::String("");
  BEN_TRACE_LINE(212);
  auto prev_dash = false;
  BEN_TRACE_LINE(213);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(214);
  while ((i < __ben_field_or_len(low))) {
    auto b = ben::str_byte_at(low, i);
    auto is_an = (((b >= static_cast<int64_t>(97LL)) && (b <= static_cast<int64_t>(122LL))) || ((b >= static_cast<int64_t>(48LL)) && (b <= static_cast<int64_t>(57LL))));
    if (is_an) {
      out += ben::str_from_byte(b);
      prev_dash = false;
    } else {
      if (((!prev_dash) && (!out.empty()))) {
        out += ben::String("-");
        prev_dash = true;
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(224);
  while (ben::str_ends_with(out, ben::String("-"))) {
    out = ben::ben_slice(out, static_cast<int64_t>(0LL), (__ben_field_or_len(out) - static_cast<int64_t>(1LL)));
  }
  BEN_TRACE_LINE(226);
  if (out.empty()) {
    return ben::String("item");
  }
  BEN_TRACE_LINE(228);
  return out;
}

ben::String core_util__human_bytes(int64_t b) {
  BEN_TRACE_FN("core_util__human_bytes", "src/core_util.ben", 230);
  BEN_TRACE_LINE(231);
  if ((b <= static_cast<int64_t>(0LL))) {
    return ben::String("0 B");
  }
  BEN_TRACE_LINE(233);
  if ((b < static_cast<int64_t>(1024LL))) {
    return (ben::to_str(b) + ben::String(" B"));
  }
  BEN_TRACE_LINE(235);
  auto v = (b * static_cast<int64_t>(10LL));
  BEN_TRACE_LINE(236);
  int64_t idx = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(237);
  auto units = ben::make_arr_or_tup(ben::String("B"), ben::String("KiB"), ben::String("MiB"), ben::String("GiB"), ben::String("TiB"), ben::String("PiB"));
  BEN_TRACE_LINE(238);
  while (((v >= static_cast<int64_t>(10240LL)) && (idx < static_cast<int64_t>(5LL)))) {
    v = (v / static_cast<int64_t>(1024LL));
    idx += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(241);
  if ((idx == static_cast<int64_t>(0LL))) {
    return (ben::to_str(b) + ben::String(" B"));
  }
  BEN_TRACE_LINE(243);
  auto whole = (v / static_cast<int64_t>(10LL));
  BEN_TRACE_LINE(244);
  auto tenths = (v % static_cast<int64_t>(10LL));
  BEN_TRACE_LINE(245);
  return (ben::to_str(whole) + ben::String(".") + ben::to_str(tenths) + ben::String(" ") + ben::to_str(units[idx]));
}

ben::String core_util__fmt_rel_ms(int64_t ms) {
  BEN_TRACE_FN("core_util__fmt_rel_ms", "src/core_util.ben", 247);
  BEN_TRACE_LINE(248);
  if ((ms <= static_cast<int64_t>(0LL))) {
    return ben::String("Never");
  }
  BEN_TRACE_LINE(250);
  auto diff = ((core_util__now_ms() - ms) / static_cast<int64_t>(1000LL));
  BEN_TRACE_LINE(251);
  if ((diff < static_cast<int64_t>(0LL))) {
    return ben::String("Just now");
  }
  BEN_TRACE_LINE(253);
  if ((diff < static_cast<int64_t>(60LL))) {
    return ben::String("Just now");
  }
  BEN_TRACE_LINE(255);
  if ((diff < static_cast<int64_t>(3600LL))) {
    return (ben::to_str((diff / static_cast<int64_t>(60LL))) + ben::String("m ago"));
  }
  BEN_TRACE_LINE(257);
  if ((diff < static_cast<int64_t>(86400LL))) {
    return (ben::to_str((diff / static_cast<int64_t>(3600LL))) + ben::String("h ago"));
  }
  BEN_TRACE_LINE(259);
  if ((diff < (static_cast<int64_t>(86400LL) * static_cast<int64_t>(14LL)))) {
    return (ben::to_str((diff / static_cast<int64_t>(86400LL))) + ben::String("d ago"));
  }
  BEN_TRACE_LINE(261);
  return core_util__fmt_date_ms(ms);
}

ben::String core_util__fmt_date_ms(int64_t ms) {
  BEN_TRACE_FN("core_util__fmt_date_ms", "src/core_util.ben", 263);
  BEN_TRACE_LINE(264);
  if ((ms <= static_cast<int64_t>(0LL))) {
    return ben::String("—");
  }
  BEN_TRACE_LINE(266);
  auto ts = (ms / static_cast<int64_t>(1000LL));
  BEN_TRACE_LINE(267);
  auto out = ben::to_str(ts);
  BEN_TRACE_LINE(268);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_localtime_r = ben::ffi_dlsym(h, ben::String("localtime_r"));
    auto fn_strftime = ben::ffi_dlsym(h, ben::String("strftime"));
    if (((fn_localtime_r != static_cast<int64_t>(0LL)) && (fn_strftime != static_cast<int64_t>(0LL)))) {
      auto tbox = ben::ffi_alloc(static_cast<int64_t>(8LL));
      auto tm_buf = ben::ffi_alloc(static_cast<int64_t>(128LL));
      auto str_buf = ben::ffi_alloc(static_cast<int64_t>(64LL));
      ben::ffi_write_i64(tbox, static_cast<int64_t>(0LL), ts);
      auto tm_ptr = ben::ffi_call2(fn_localtime_r, tbox, tm_buf);
      if ((tm_ptr != static_cast<int64_t>(0LL))) {
        auto n = ben::ffi_call4(fn_strftime, str_buf, static_cast<int64_t>(64LL), ben::ffi_cstr(ben::String("%Y-%m-%d %H:%M")), tm_ptr);
        if ((n > static_cast<int64_t>(0LL))) {
          out = ben::ffi_read_cstr(str_buf).trim();
        }
      }
      ben::ffi_free(str_buf);
      ben::ffi_free(tm_buf);
      ben::ffi_free(tbox);
    }
  }
  BEN_TRACE_LINE(285);
  return out;
}

ben::String core_util__fmt_utc_stamp(int64_t ts, const ben::String& fmt) {
  BEN_TRACE_FN("core_util__fmt_utc_stamp", "src/core_util.ben", 287);
  BEN_TRACE_LINE(288);
  auto out = ben::to_str(ts);
  BEN_TRACE_LINE(289);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_gmtime_r = ben::ffi_dlsym(h, ben::String("gmtime_r"));
    auto fn_strftime = ben::ffi_dlsym(h, ben::String("strftime"));
    if (((fn_gmtime_r != static_cast<int64_t>(0LL)) && (fn_strftime != static_cast<int64_t>(0LL)))) {
      auto tbox = ben::ffi_alloc(static_cast<int64_t>(8LL));
      auto tm_buf = ben::ffi_alloc(static_cast<int64_t>(128LL));
      auto str_buf = ben::ffi_alloc(static_cast<int64_t>(64LL));
      ben::ffi_write_i64(tbox, static_cast<int64_t>(0LL), ts);
      auto tm_ptr = ben::ffi_call2(fn_gmtime_r, tbox, tm_buf);
      if ((tm_ptr != static_cast<int64_t>(0LL))) {
        auto n = ben::ffi_call4(fn_strftime, str_buf, static_cast<int64_t>(64LL), ben::ffi_cstr(fmt), tm_ptr);
        if ((n > static_cast<int64_t>(0LL))) {
          out = ben::ffi_read_cstr(str_buf).trim();
        }
      }
      ben::ffi_free(str_buf);
      ben::ffi_free(tm_buf);
      ben::ffi_free(tbox);
    }
  }
  BEN_TRACE_LINE(306);
  return out;
}

ben::String core_util__fmt_iso_now() {
  BEN_TRACE_FN("core_util__fmt_iso_now", "src/core_util.ben", 308);
  BEN_TRACE_LINE(309);
  return core_util__fmt_utc_stamp(core_util__now_secs(), ben::String("%Y-%m-%dT%H:%M:%SZ"));
}

ben::String core_util__fmt_duration(int64_t start_ms, int64_t end_ms) {
  BEN_TRACE_FN("core_util__fmt_duration", "src/core_util.ben", 311);
  BEN_TRACE_LINE(312);
  if ((((start_ms <= static_cast<int64_t>(0LL)) || (end_ms <= static_cast<int64_t>(0LL))) || (end_ms < start_ms))) {
    return ben::String("—");
  }
  BEN_TRACE_LINE(314);
  auto s = (((end_ms - start_ms) + static_cast<int64_t>(500LL)) / static_cast<int64_t>(1000LL));
  BEN_TRACE_LINE(315);
  if ((s < static_cast<int64_t>(1LL))) {
    s = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(317);
  if ((s < static_cast<int64_t>(60LL))) {
    return (ben::to_str(s) + ben::String("s"));
  }
  BEN_TRACE_LINE(319);
  if ((s < static_cast<int64_t>(3600LL))) {
    return (ben::to_str((s / static_cast<int64_t>(60LL))) + ben::String("m ") + ben::to_str((s % static_cast<int64_t>(60LL))) + ben::String("s"));
  }
  BEN_TRACE_LINE(321);
  return (ben::to_str((s / static_cast<int64_t>(3600LL))) + ben::String("h ") + ben::to_str(((s % static_cast<int64_t>(3600LL)) / static_cast<int64_t>(60LL))) + ben::String("m"));
}

ben::String core_util__shell_quote(const ben::String& s) {
  BEN_TRACE_FN("core_util__shell_quote", "src/core_util.ben", 323);
  BEN_TRACE_LINE(324);
  auto rep = string__replace(s, ben::make_arr_or_tup(ben::String("'"), ben::String("'\"'\"'")));
  BEN_TRACE_LINE(325);
  return (ben::String("'") + ben::to_str(rep) + ben::String("'"));
}

int64_t core_util__clamp_i64(int64_t v, int64_t lo, int64_t hi) {
  BEN_TRACE_FN("core_util__clamp_i64", "src/core_util.ben", 327);
  BEN_TRACE_LINE(328);
  if ((v < lo)) {
    return lo;
  }
  BEN_TRACE_LINE(330);
  if ((v > hi)) {
    return hi;
  }
  BEN_TRACE_LINE(332);
  return v;
}

