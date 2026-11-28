//! Cross-platform application directories for Cairn (XDG on Linux,
//! Library on macOS, AppData on Windows), with `CAIRN_*` overrides for tests.

use std::path::PathBuf;

pub fn home_dir() -> PathBuf {
    std::env::var_os("HOME")
        .or_else(|| std::env::var_os("USERPROFILE"))
        .map(PathBuf::from)
        .unwrap_or_else(std::env::temp_dir)
}

pub fn config_home() -> PathBuf {
    #[cfg(target_os = "macos")]
    {
        if let Some(p) = std::env::var_os("XDG_CONFIG_HOME").filter(|v| !v.is_empty()) {
            return PathBuf::from(p);
        }
        return home_dir().join("Library/Application Support");
    }
    #[cfg(target_os = "windows")]
    {
        if let Some(p) = std::env::var_os("APPDATA").filter(|v| !v.is_empty()) {
            return PathBuf::from(p);
        }
        return home_dir().join("AppData/Roaming");
    }
    #[cfg(not(any(target_os = "macos", target_os = "windows")))]
    {
        std::env::var_os("XDG_CONFIG_HOME")
            .filter(|v| !v.is_empty())
            .map(PathBuf::from)
            .unwrap_or_else(|| home_dir().join(".config"))
    }
}

pub fn state_home() -> PathBuf {
    #[cfg(target_os = "macos")]
    {
        if let Some(p) = std::env::var_os("XDG_STATE_HOME").filter(|v| !v.is_empty()) {
            return PathBuf::from(p);
        }
        return home_dir().join("Library/Application Support");
    }
    #[cfg(target_os = "windows")]
    {
        if let Some(p) = std::env::var_os("LOCALAPPDATA").filter(|v| !v.is_empty()) {
            return PathBuf::from(p);
        }
        return home_dir().join("AppData/Local");
    }
    #[cfg(not(any(target_os = "macos", target_os = "windows")))]
    {
        std::env::var_os("XDG_STATE_HOME")
            .filter(|v| !v.is_empty())
            .map(PathBuf::from)
            .unwrap_or_else(|| home_dir().join(".local/state"))
    }
}

pub fn cache_home() -> PathBuf {
    #[cfg(target_os = "macos")]
    {
        if let Some(p) = std::env::var_os("XDG_CACHE_HOME").filter(|v| !v.is_empty()) {
            return PathBuf::from(p);
        }
        return home_dir().join("Library/Caches");
    }
    #[cfg(target_os = "windows")]
    {
        if let Some(p) = std::env::var_os("LOCALAPPDATA").filter(|v| !v.is_empty()) {
            return PathBuf::from(p).join("Cache");
        }
        return std::env::temp_dir().join("cairn-cache");
    }
    #[cfg(not(any(target_os = "macos", target_os = "windows")))]
    {
        std::env::var_os("XDG_CACHE_HOME")
            .filter(|v| !v.is_empty())
            .map(PathBuf::from)
            .unwrap_or_else(|| home_dir().join(".cache"))
    }
}

pub fn runtime_dir() -> PathBuf {
    if let Some(p) = std::env::var_os("CAIRN_RUNTIME_DIR").filter(|v| !v.is_empty()) {
        return PathBuf::from(p);
    }
    if let Some(p) = std::env::var_os("XDG_RUNTIME_DIR").filter(|v| !v.is_empty()) {
        return PathBuf::from(p).join("cairn");
    }
    #[cfg(unix)]
    {
        let uid = unsafe { libc::geteuid() };
        std::env::temp_dir().join(format!("cairn-{uid}"))
    }
    #[cfg(not(unix))]
    {
        std::env::temp_dir().join("cairn")
    }
}

pub fn config_dir() -> PathBuf {
    if let Some(p) = std::env::var_os("CAIRN_CONFIG_DIR").filter(|v| !v.is_empty()) {
        return PathBuf::from(p);
    }
    config_home().join("cairn")
}

pub fn state_dir() -> PathBuf {
    if let Some(p) = std::env::var_os("CAIRN_STATE_DIR").filter(|v| !v.is_empty()) {
        return PathBuf::from(p);
    }
    state_home().join("cairn")
}

pub fn config_file() -> PathBuf {
    config_dir().join("config.json")
}

pub fn db_file() -> PathBuf {
    state_dir().join("cairn.db")
}

pub fn secrets_dir() -> PathBuf {
    state_dir().join("secrets")
}

pub fn live_dir() -> PathBuf {
    runtime_dir().join("live")
}

pub fn systemd_user_dir() -> PathBuf {
    if let Some(p) = std::env::var_os("CAIRN_SYSTEMD_DIR").filter(|v| !v.is_empty()) {
        return PathBuf::from(p);
    }
    #[cfg(target_os = "macos")]
    {
        return home_dir().join("Library/LaunchAgents");
    }
    #[cfg(target_os = "windows")]
    {
        return state_dir().join("tasks");
    }
    #[cfg(not(any(target_os = "macos", target_os = "windows")))]
    {
        config_home().join("systemd/user")
    }
}

pub fn restic_cache_dir() -> PathBuf {
    cache_home().join("restic")
}

pub fn hearth_settings_file() -> PathBuf {
    config_home().join("hearth/settings.json")
}

/// Locate a bundled helper binary (`restic`, `rclone`) shipped inside Cairn's
/// package (next to `cairn` on Windows/macOS/Flatpak, or under
/// `../libexec/cairn/` in AppImage).
pub fn find_bundled_tool(name: &str) -> Option<PathBuf> {
    let exe = std::env::current_exe().ok()?;
    let bin_dir = exe.parent()?;
    #[cfg(windows)]
    let file = format!("{name}.exe");
    #[cfg(not(windows))]
    let file = name.to_string();

    for candidate in [
        bin_dir.join(&file),
        bin_dir.join("..").join("libexec").join("cairn").join(&file),
    ] {
        if candidate.is_file() {
            return Some(candidate);
        }
    }
    None
}
