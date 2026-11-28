//! Cross-platform desktop integration:
//! - Linux: Grove / FileManager1 / xdg-open + FileChooser D-Bus portal
//! - macOS: Finder (`open -R`), `open`, AppleScript folder chooser
//! - Windows: Explorer (`/select,`), `cmd /C start`, PowerShell FolderBrowserDialog

use anyhow::Result;
use std::process::{Command, Stdio};

fn run_detached(cmd: &str, args: &[&str]) -> bool {
    match Command::new(cmd)
        .args(args)
        .stdin(Stdio::null())
        .stdout(Stdio::null())
        .stderr(Stdio::null())
        .spawn()
    {
        Ok(mut c) => {
            let _ = c.wait();
            true
        }
        Err(_) => false,
    }
}

pub fn show_in_file_manager(path: &str) {
    #[cfg(target_os = "linux")]
    {
        if run_detached("grove", &["--select", path]) {
            return;
        }
        let uri = format!("file://{path}");
        let ok = zbus::blocking::Connection::session()
            .and_then(|c| {
                c.call_method(
                    Some("org.freedesktop.FileManager1"),
                    "/org/freedesktop/FileManager1",
                    Some("org.freedesktop.FileManager1"),
                    "ShowItems",
                    &(vec![uri.as_str()], ""),
                )
                .map(|_| ())
            })
            .is_ok();
        if !ok {
            let dir = std::path::Path::new(path)
                .parent()
                .map(|p| p.to_string_lossy().into_owned())
                .unwrap_or_else(|| path.to_string());
            run_detached("xdg-open", &[&dir]);
        }
    }
    #[cfg(target_os = "macos")]
    {
        run_detached("open", &["-R", path]);
    }
    #[cfg(target_os = "windows")]
    {
        run_detached("explorer", &[&format!("/select,{path}")]);
    }
}

pub fn open_file(path: &str) {
    #[cfg(target_os = "linux")]
    {
        run_detached("xdg-open", &[path]);
    }
    #[cfg(target_os = "macos")]
    {
        run_detached("open", &[path]);
    }
    #[cfg(target_os = "windows")]
    {
        run_detached("cmd", &["/C", "start", "", path]);
    }
}

pub fn choose_folder(current: &str) -> Result<Option<String>> {
    #[cfg(target_os = "linux")]
    {
        use anyhow::{anyhow, bail};
        use std::collections::HashMap;
        use zbus::zvariant::{OwnedValue, Value};
        let conn = zbus::blocking::Connection::session()?;
        let token = format!("cairn{}", std::process::id());
        let sender = conn
            .unique_name()
            .ok_or_else(|| anyhow!("no D-Bus name"))?
            .trim_start_matches(':')
            .replace('.', "_");
        let path = format!("/org/freedesktop/portal/desktop/request/{sender}/{token}");
        let request = zbus::blocking::Proxy::new(
            &conn,
            "org.freedesktop.portal.Desktop",
            path.as_str(),
            "org.freedesktop.portal.Request",
        )?;
        let mut responses = request.receive_signal("Response")?;
        let mut opts: HashMap<&str, Value> = HashMap::new();
        opts.insert("handle_token", Value::from(token.as_str()));
        opts.insert("directory", Value::from(true));
        opts.insert("accept_label", Value::from("Choose"));
        if !current.is_empty() {
            let mut cur = current.as_bytes().to_vec();
            cur.push(0);
            opts.insert("current_folder", Value::from(cur));
        }
        conn.call_method(
            Some("org.freedesktop.portal.Desktop"),
            "/org/freedesktop/portal/desktop",
            Some("org.freedesktop.portal.FileChooser"),
            "OpenFile",
            &("", "Choose a Folder", opts),
        )
        .map_err(|e| anyhow!("The desktop's folder chooser isn't available ({e})."))?;
        let Some(msg) = responses.next() else {
            bail!("The folder chooser closed unexpectedly.")
        };
        let (code, results): (u32, HashMap<String, OwnedValue>) = msg.body().deserialize()?;
        if code != 0 {
            return Ok(None);
        }
        let uris: Vec<String> = results
            .get("uris")
            .and_then(|v| Vec::<String>::try_from(v.try_clone().ok()?).ok())
            .unwrap_or_default();
        let Some(uri) = uris.first() else {
            return Ok(None);
        };
        let p = uri.strip_prefix("file://").unwrap_or(uri);
        Ok(Some(percent_decode(p)))
    }
    #[cfg(target_os = "macos")]
    {
        let _ = current;
        let out = Command::new("osascript")
            .args(["-e", "POSIX path of (choose folder with prompt \"Choose a Folder\")"])
            .output()?;
        if !out.status.success() {
            return Ok(None);
        }
        let s = String::from_utf8_lossy(&out.stdout).trim().to_string();
        Ok(if s.is_empty() { None } else { Some(s) })
    }
    #[cfg(target_os = "windows")]
    {
        let _ = current;
        let script = "Add-Type -AssemblyName System.Windows.Forms; $d = New-Object System.Windows.Forms.FolderBrowserDialog; if ($d.ShowDialog() -eq 'OK') { Write-Output $d.SelectedPath }";
        let out = Command::new("powershell")
            .args(["-NoProfile", "-Command", script])
            .output()?;
        if !out.status.success() {
            return Ok(None);
        }
        let s = String::from_utf8_lossy(&out.stdout).trim().to_string();
        Ok(if s.is_empty() { None } else { Some(s) })
    }
}

#[cfg(target_os = "linux")]
fn percent_decode(s: &str) -> String {
    let b = s.as_bytes();
    let mut out = Vec::with_capacity(b.len());
    let mut i = 0;
    while i < b.len() {
        if b[i] == b'%' && i + 2 < b.len() {
            if let Ok(v) = u8::from_str_radix(&s[i + 1..i + 3], 16) {
                out.push(v);
                i += 3;
                continue;
            }
        }
        out.push(b[i]);
        i += 1;
    }
    String::from_utf8_lossy(&out).into_owned()
}
