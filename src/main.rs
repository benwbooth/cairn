//! cairn: Restic & rclone backup manager with Hearth Qt Quick UI, CLI, and
//! systemd --user timers.

// Release builds on Windows open no console window next to the GUI.
#![cfg_attr(all(windows, not(debug_assertions)), windows_subsystem = "windows")]

mod bridge;
mod controller;
mod desktop;
mod single;

use bridge::ffi;
use cairn_core::cli;
use cxx_qt_lib::QString;

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    if let Some(cmd) = args.first() {
        if cli::COMMANDS.contains(&cmd.as_str()) {
            if let Err(e) = cli::run(cmd, args[1..].to_vec()) {
                eprintln!("cairn: {e:#}");
                std::process::exit(1);
            }
            return;
        }
    }

    let mut open_page = String::new();
    let mut open_id = String::new();
    let mut i = 0;
    while i < args.len() {
        let next = args.get(i + 1).cloned().unwrap_or_default();
        let abs = || {
            std::env::current_dir()
                .unwrap_or_default()
                .join(&next)
                .to_string_lossy()
                .into_owned()
        };
        match args[i].as_str() {
            "--repo" => {
                open_page = "repo".into();
                open_id = next;
                i += 1;
            }
            "--plan" => {
                open_page = "plan".into();
                open_id = next;
                i += 1;
            }
            "--page" => {
                open_page = next;
                i += 1;
            }
            "--screenshot" => {
                std::env::set_var("CAIRN_SCREENSHOT", abs());
                i += 1;
            }
            "--help" | "-h" | "help" => {
                print!("{}", cli::USAGE);
                return;
            }
            "--version" | "version" => {
                println!("cairn {}", env!("CARGO_PKG_VERSION"));
                return;
            }
            other => {
                eprintln!("cairn: unknown option {other}\n\n{}", cli::USAGE);
                std::process::exit(2);
            }
        }
        i += 1;
    }

    if !open_page.is_empty() {
        std::env::set_var("CAIRN_OPEN_PAGE", &open_page);
    }
    if !open_id.is_empty() {
        std::env::set_var("CAIRN_OPEN_ID", &open_id);
    }

    // Single GUI window at a time; tests & screenshots always launch isolated.
    if std::env::var_os("CAIRN_SCREENSHOT").is_none() && std::env::var_os("CAIRN_TEST").is_none() {
        let token = std::env::var("XDG_ACTIVATION_TOKEN").unwrap_or_default();
        let request = serde_json::json!({
            "token": token,
            "page": open_page,
            "id": open_id,
        });
        if !single::claim_or_forward(&request) {
            return;
        }
    }

    // Read Hearth's appearance (light/dark/accent/reduceMotion) so Cairn matches the shell.
    let hearth = cairn_core::paths::hearth_settings_file();
    if let Ok(t) = std::fs::read_to_string(hearth) {
        if let Ok(v) = serde_json::from_str::<serde_json::Value>(&t) {
            std::env::set_var("CAIRN_HEARTH", v["appearance"].to_string());
        }
    }

    set_qt_env("QT_QUICK_CONTROLS_STYLE", "Basic");
    if let Some(p) = option_env!("CAIRN_QT_PLUGINS").filter(|p| std::path::Path::new(p).is_dir()) {
        let old = std::env::var("QT_PLUGIN_PATH").unwrap_or_default();
        #[cfg(windows)]
        const SEP: char = ';';
        #[cfg(not(windows))]
        const SEP: char = ':';
        set_qt_env(
            "QT_PLUGIN_PATH",
            if old.is_empty() {
                p.to_string()
            } else {
                format!("{p}{SEP}{old}")
            },
        );
    }

    ffi::cairn_create_app();
    let import = option_env!("CAIRN_QT_QML")
        .filter(|p| std::path::Path::new(p).exists())
        .unwrap_or("");
    let code = ffi::cairn_run(
        &QString::from("qrc:/qt/qml/Cairn/qml/Main.qml"),
        &QString::from(import),
    );
    cairn_core::mount_browse::unmount_all();
    std::process::exit(code);
}

fn set_qt_env(name: &str, value: impl AsRef<std::ffi::OsStr>) {
    let note = format!("__APP_ORIG_{name}");
    if std::env::var_os(&note).is_none() {
        let was = std::env::var_os(name)
            .map(|v| {
                let mut s = std::ffi::OsString::from("=");
                s.push(v);
                s
            })
            .unwrap_or_default();
        #[allow(unused_unsafe)]
        unsafe {
            std::env::set_var(&note, was);
        }
    }
    #[allow(unused_unsafe)]
    unsafe {
        std::env::set_var(name, value);
    }
}
