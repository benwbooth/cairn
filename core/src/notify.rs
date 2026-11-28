//! Cross-platform desktop notifications:
//! - Linux: `org.freedesktop.Notifications` (Hearth's notification server)
//! - macOS: `osascript` Notification Center
//! - Windows: best-effort PowerShell toast

pub fn send(summary: &str, body: &str, urgent: bool) {
    if std::env::var_os("CAIRN_NO_NOTIFY").is_some()
        || std::env::var("DBUS_SESSION_BUS_ADDRESS")
            .map(|v| v == "disabled:")
            .unwrap_or(false)
    {
        return;
    }

    #[cfg(target_os = "linux")]
    {
        use std::collections::HashMap;
        use zbus::zvariant::Value;
        let Ok(conn) = zbus::blocking::Connection::session() else {
            return;
        };
        let mut hints: HashMap<&str, Value> = HashMap::new();
        hints.insert("urgency", Value::U8(if urgent { 2 } else { 1 }));
        hints.insert("desktop-entry", Value::from("cairn"));
        let actions: Vec<&str> = Vec::new();
        let _ = conn.call_method(
            Some("org.freedesktop.Notifications"),
            "/org/freedesktop/Notifications",
            Some("org.freedesktop.Notifications"),
            "Notify",
            &(
                "Cairn",
                0u32,
                "cairn",
                summary,
                body,
                actions,
                hints,
                if urgent { 0i32 } else { 6000i32 },
            ),
        );
    }

    #[cfg(target_os = "macos")]
    {
        let _ = urgent;
        let esc = |s: &str| s.replace('\\', "\\\\").replace('"', "\\\"");
        let script = format!(
            "display notification \"{}\" with title \"Cairn\" subtitle \"{}\"",
            esc(body),
            esc(summary)
        );
        let _ = std::process::Command::new("osascript")
            .args(["-e", &script])
            .status();
    }

    #[cfg(target_os = "windows")]
    {
        let _ = (summary, body, urgent);
    }
}
