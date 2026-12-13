#include "ben_common.hpp"

CairnTheme ui_theme__cairn_theme_dark() {
  BEN_TRACE_FN("ui_theme__cairn_theme_dark", "src/ui_theme.ben", 22);
  BEN_TRACE_LINE(23);
  return CairnTheme{true, ui__rgb(static_cast<int64_t>(30LL), static_cast<int64_t>(30LL), static_cast<int64_t>(32LL)), ui__rgb(static_cast<int64_t>(51LL), static_cast<int64_t>(53LL), static_cast<int64_t>(56LL)), ui__rgb(static_cast<int64_t>(48LL), static_cast<int64_t>(48LL), static_cast<int64_t>(49LL)), ui__rgb(static_cast<int64_t>(62LL), static_cast<int64_t>(63LL), static_cast<int64_t>(66LL)), ui__rgb(static_cast<int64_t>(36LL), static_cast<int64_t>(37LL), static_cast<int64_t>(40LL)), ui__rgb(static_cast<int64_t>(52LL), static_cast<int64_t>(53LL), static_cast<int64_t>(57LL)), ui__rgb(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL)), ui__rgb(static_cast<int64_t>(48LL), static_cast<int64_t>(209LL), static_cast<int64_t>(88LL)), ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL)), ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL)), ui__rgb(static_cast<int64_t>(245LL), static_cast<int64_t>(245LL), static_cast<int64_t>(247LL)), ui__rgb(static_cast<int64_t>(156LL), static_cast<int64_t>(158LL), static_cast<int64_t>(166LL)), ui__rgb(static_cast<int64_t>(115LL), static_cast<int64_t>(118LL), static_cast<int64_t>(126LL)), ui__rgba(static_cast<int64_t>(30LL), static_cast<int64_t>(31LL), static_cast<int64_t>(36LL), static_cast<int64_t>(226LL)), ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(44LL))};
}

CairnTheme ui_theme__cairn_theme_light() {
  BEN_TRACE_FN("ui_theme__cairn_theme_light", "src/ui_theme.ben", 42);
  BEN_TRACE_LINE(43);
  return CairnTheme{false, ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ui__rgb(static_cast<int64_t>(244LL), static_cast<int64_t>(244LL), static_cast<int64_t>(246LL)), ui__rgb(static_cast<int64_t>(245LL), static_cast<int64_t>(245LL), static_cast<int64_t>(247LL)), ui__rgb(static_cast<int64_t>(224LL), static_cast<int64_t>(224LL), static_cast<int64_t>(228LL)), ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ui__rgb(static_cast<int64_t>(226LL), static_cast<int64_t>(226LL), static_cast<int64_t>(230LL)), ui__rgb(static_cast<int64_t>(0LL), static_cast<int64_t>(122LL), static_cast<int64_t>(255LL)), ui__rgb(static_cast<int64_t>(40LL), static_cast<int64_t>(205LL), static_cast<int64_t>(65LL)), ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(149LL), static_cast<int64_t>(0LL)), ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(59LL), static_cast<int64_t>(48LL)), ui__rgb(static_cast<int64_t>(29LL), static_cast<int64_t>(29LL), static_cast<int64_t>(31LL)), ui__rgb(static_cast<int64_t>(110LL), static_cast<int64_t>(110LL), static_cast<int64_t>(116LL)), ui__rgb(static_cast<int64_t>(150LL), static_cast<int64_t>(150LL), static_cast<int64_t>(156LL)), ui__rgba(static_cast<int64_t>(248LL), static_cast<int64_t>(248LL), static_cast<int64_t>(250LL), static_cast<int64_t>(236LL)), ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(215LL))};
}

CairnTheme ui_theme__for_mode(bool dark) {
  BEN_TRACE_FN("ui_theme__for_mode", "src/ui_theme.ben", 62);
  BEN_TRACE_LINE(63);
  if (dark) {
    return ui_theme__cairn_theme_dark();
  }
  BEN_TRACE_LINE(65);
  return ui_theme__cairn_theme_light();
}

Color ui_theme__status_color(const CairnTheme& th, const ben::String& st) {
  BEN_TRACE_FN("ui_theme__status_color", "src/ui_theme.ben", 67);
  BEN_TRACE_LINE(68);
  if ((st == ben::String("success"))) {
    return th.green;
  }
  BEN_TRACE_LINE(70);
  if ((st == ben::String("warning"))) {
    return th.warn;
  }
  BEN_TRACE_LINE(72);
  if ((st == ben::String("error"))) {
    return th.danger;
  }
  BEN_TRACE_LINE(74);
  if ((st == ben::String("running"))) {
    return th.accent;
  }
  BEN_TRACE_LINE(76);
  return th.fg_dim;
}

