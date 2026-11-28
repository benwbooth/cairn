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
    #[cfg(not(target_os = "macos"))]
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
