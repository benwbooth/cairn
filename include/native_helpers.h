// Qt-side helpers Cairn's Rust code calls: the application (native text),
// the QML engine with its theme-icon provider, clipboard, and screenshot hook.
#pragma once

#include <QtCore/QString>
#include "rust/cxx.h"

// The application object: native text rendering, names, fonts, icons.
void cairn_create_app();
// Create the QML engine, load `url`, run the event loop.
int cairn_run(const QString& url, const QString& importPath);
// The icon theme to match light or dark.
void cairn_set_icon_theme(bool dark);
// Test hook: save every visible window (the first to `path`, others to
// path-1.png, path-2.png...).
void cairn_grab_windows(const QString& path);
// Put text on the clipboard (GUI thread).
void cairn_copy_text(const QString& text);
