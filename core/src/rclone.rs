//! Hearth Cloud Drives / rclone integration.
//!
//! Reads the shared rclone configuration managed by Hearth (`Settings ›
//! Internet Accounts › Cloud Drives` / `hearth-rclone`), lets users browse
//! folders inside any configured remote, tests connectivity, and opens
//! Hearth's Cloud Drives wizard to add new drives.

use anyhow::{bail, Result};
use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::process::{Command, Stdio};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RcloneRemote {
    pub name: String,
    pub rtype: String,
    pub title: String,
    pub summary: String,
    pub icon: String,
    pub needs_bucket: bool,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RcloneOverview {
    pub available: bool,
    pub version: String,
    pub hearth_available: bool,
    pub remotes: Vec<RcloneRemote>,
}

pub fn binary(override_bin: &str) -> String {
    if !override_bin.trim().is_empty() {
        return override_bin.trim().to_string();
    }
    if let Ok(p) = std::env::var("CAIRN_RCLONE") {
        if !p.trim().is_empty() {
            return p;
        }
    }
    if let Some(bundled) = crate::paths::find_bundled_tool("rclone") {
        return bundled.to_string_lossy().into_owned();
    }
    "rclone".into()
}

pub fn version(override_bin: &str) -> Option<String> {
    let out = Command::new(binary(override_bin))
        .arg("version")
        .stdin(Stdio::null())
        .output()
        .ok()?;
    if !out.status.success() {
        return None;
    }
    String::from_utf8_lossy(&out.stdout)
        .lines()
        .next()
        .map(|s| s.trim().to_string())
}

/// Whether Hearth's Settings / Internet Accounts D-Bus service or hearth-ipc is available.
pub fn hearth_available() -> bool {
    #[cfg(not(target_os = "linux"))]
    {
        false
    }
    #[cfg(target_os = "linux")]
    {
        if std::env::var("DBUS_SESSION_BUS_ADDRESS")
            .map(|v| v == "disabled:")
            .unwrap_or(false)
        {
            return false;
        }
        if let Ok(c) = zbus::blocking::Connection::session() {
            if c.call_method(
                Some("org.freedesktop.DBus"),
                "/org/freedesktop/DBus",
                Some("org.freedesktop.DBus"),
                "NameHasOwner",
                &("io.github.benwbooth.Accounts",),
            )
            .ok()
            .and_then(|r| r.body().deserialize::<bool>().ok())
                == Some(true)
            {
                return true;
            }
            if c.call_method(
                Some("org.freedesktop.DBus"),
                "/org/freedesktop/DBus",
                Some("org.freedesktop.DBus"),
                "ListActivatableNames",
                &(),
            )
            .ok()
            .and_then(|r| r.body().deserialize::<Vec<String>>().ok())
            .is_some_and(|v| v.iter().any(|n| n == "io.github.benwbooth.Accounts"))
            {
                return true;
            }
        }
        Command::new("which")
            .arg("hearth-ipc")
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .status()
            .map(|s| s.success())
            .unwrap_or(false)
    }
}

/// Open Hearth's Settings › Internet Accounts › Cloud Drives wizard (Linux / Hearth).
pub fn open_hearth_cloud_drives(arg: &str) -> bool {
    #[cfg(not(target_os = "linux"))]
    {
        let _ = arg;
        false
    }
    #[cfg(target_os = "linux")]
    {
        if let Ok(c) = zbus::blocking::Connection::session() {
            if c.call_method(
                Some("io.github.benwbooth.Accounts"),
                "/io/github/benwbooth/Accounts",
                Some("io.github.benwbooth.Accounts1"),
                "OpenSettings",
                &(arg,),
            )
            .ok()
            .and_then(|m| m.body().deserialize::<bool>().ok())
                == Some(true)
            {
                return true;
            }
        }
        Command::new("hearth-ipc")
            .args(["call", "settings", "open", &format!("accounts:{arg}")])
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .status()
            .map(|s| s.success())
            .unwrap_or(false)
    }
}

const SUMMARY_KEYS: &[&str] = &[
    "provider",
    "host",
    "user",
    "username",
    "url",
    "endpoint",
    "region",
    "remote",
    "upstreams",
    "account",
    "vendor",
    "apple_id",
    "email",
    "drive_type",
];

fn is_secret_key(k: &str) -> bool {
    let low = k.to_ascii_lowercase();
    [
        "pass",
        "secret",
        "token",
        "key",
        "cookie",
        "credential",
        "sas_url",
        "connection_string",
        "otp",
    ]
    .iter()
    .any(|w| low.contains(w))
}

fn friendly_title(rtype: &str, provider: Option<&str>) -> String {
    if rtype == "s3" {
        if let Some(p) = provider {
            return match p {
                "AWS" => "Amazon S3".into(),
                "Cloudflare" => "Cloudflare R2".into(),
                "Wasabi" => "Wasabi".into(),
                "Backblaze" => "Backblaze B2 (S3)".into(),
                "DigitalOcean" => "DigitalOcean Spaces".into(),
                "Minio" => "MinIO".into(),
                other => format!("S3 ({other})"),
            };
        }
        return "S3-compatible Storage".into();
    }
    match rtype {
        "drive" => "Google Drive".into(),
        "onedrive" => "OneDrive".into(),
        "dropbox" => "Dropbox".into(),
        "b2" => "Backblaze B2".into(),
        "sftp" => "SFTP / SSH".into(),
        "webdav" => "WebDAV".into(),
        "smb" => "SMB / Samba".into(),
        "ftp" => "FTP".into(),
        "box" => "Box".into(),
        "pcloud" => "pCloud".into(),
        "mega" => "MEGA".into(),
        "protondrive" => "Proton Drive".into(),
        "iclouddrive" => "iCloud Drive".into(),
        "koofr" => "Koofr".into(),
        "crypt" => "Encrypted (rclone crypt)".into(),
        "google cloud storage" => "Google Cloud Storage".into(),
        "local" => "Local Disk".into(),
        other => other.to_string(),
    }
}

fn is_bucket_backend(rtype: &str) -> bool {
    matches!(
        rtype,
        "b2" | "s3"
            | "google cloud storage"
            | "azureblob"
            | "swift"
            | "storj"
            | "oracleobjectstorage"
            | "qingstor"
            | "oos"
    )
}

fn icon_for_type(rtype: &str) -> String {
    match rtype {
        "drive" | "google photos" | "google cloud storage" => "folder-gdrive|folder-cloud".into(),
        "dropbox" => "folder-dropbox|folder-cloud".into(),
        "sftp" | "ftp" | "smb" | "webdav" | "http" => "network-server|folder-remote".into(),
        "crypt" => "folder-locked|folder-cloud".into(),
        "local" | "alias" => "drive-harddisk|folder".into(),
        _ => "folder-cloud|network-server".into(),
    }
}

/// List all rclone remotes configured on this machine (same config Hearth manages).
pub fn list_remotes(override_bin: &str) -> RcloneOverview {
    let ver = version(override_bin);
    let hearth = hearth_available();
    if std::env::var_os("CAIRN_DEMO").is_some() {
        return RcloneOverview {
            available: true,
            version: ver.unwrap_or_else(|| "rclone v1.76.0".into()),
            hearth_available: true,
            remotes: vec![
                RcloneRemote {
                    name: "b2-backups".into(),
                    rtype: "b2".into(),
                    title: "Backblaze B2".into(),
                    summary: "b2-eu-central".into(),
                    icon: icon_for_type("b2"),
                    needs_bucket: true,
                },
                RcloneRemote {
                    name: "gdrive".into(),
                    rtype: "drive".into(),
                    title: "Google Drive".into(),
                    summary: "drive".into(),
                    icon: icon_for_type("drive"),
                    needs_bucket: false,
                },
                RcloneRemote {
                    name: "nas-sftp".into(),
                    rtype: "sftp".into(),
                    title: "SFTP / SSH".into(),
                    summary: "nas.local · ben".into(),
                    icon: icon_for_type("sftp"),
                    needs_bucket: false,
                },
            ],
        };
    }
    let Some(version_str) = ver else {
        return RcloneOverview {
            available: false,
            version: String::new(),
            hearth_available: hearth,
            remotes: Vec::new(),
        };
    };

    let out = Command::new(binary(override_bin))
        .args(["config", "dump"])
        .stdin(Stdio::null())
        .output();
    let mut remotes = Vec::new();
    if let Ok(o) = out {
        if o.status.success() {
            if let Ok(Value::Object(map)) = serde_json::from_slice::<Value>(&o.stdout) {
                for (name, conf) in map {
                    let rtype = conf
                        .get("type")
                        .and_then(|v| v.as_str())
                        .unwrap_or("")
                        .to_string();
                    let provider = conf.get("provider").and_then(|v| v.as_str());
                    let mut bits = Vec::new();
                    for k in SUMMARY_KEYS {
                        if !is_secret_key(k) {
                            if let Some(v) = conf.get(*k).and_then(|x| x.as_str()) {
                                if !v.is_empty() {
                                    bits.push(v.to_string());
                                }
                            }
                        }
                    }
                    bits.truncate(3);
                    remotes.push(RcloneRemote {
                        name,
                        title: friendly_title(&rtype, provider),
                        icon: icon_for_type(&rtype),
                        needs_bucket: is_bucket_backend(&rtype),
                        rtype,
                        summary: bits.join(" · "),
                    });
                }
            }
        }
    }
    remotes.sort_by(|a, b| a.name.to_lowercase().cmp(&b.name.to_lowercase()));
    RcloneOverview {
        available: true,
        version: version_str,
        hearth_available: hearth,
        remotes,
    }
}

/// Browse subdirectories at `<remote>:<path>` via `rclone lsf --dirs-only`.
pub fn list_dirs(override_bin: &str, remote: &str, path: &str) -> Result<Vec<String>> {
    list_dirs_with_env(override_bin, remote, path, &[])
}

pub fn list_dirs_with_env(
    override_bin: &str,
    remote: &str,
    path: &str,
    extra_env: &[(String, String)],
) -> Result<Vec<String>> {
    let remote = remote.trim().trim_end_matches(':');
    let path = path.trim().trim_start_matches('/');
    let target = if path.is_empty() {
        format!("{remote}:")
    } else {
        format!("{remote}:{path}")
    };
    let mut cmd = Command::new(binary(override_bin));
    cmd.args(["lsf", "--dirs-only", "--max-depth", "1", &target])
        .stdin(Stdio::null());
    for (k, v) in extra_env {
        cmd.env(k, v);
    }
    let out = cmd.output()?;
    if !out.status.success() {
        let err = String::from_utf8_lossy(&out.stderr);
        let msg = err
            .lines()
            .rev()
            .find(|l| !l.trim().is_empty() && !l.contains("NOTICE"))
            .unwrap_or("Couldn't list folders on remote");
        bail!("{}", msg.trim());
    }
    let mut dirs: Vec<String> = String::from_utf8_lossy(&out.stdout)
        .lines()
        .map(|l| l.trim().trim_end_matches('/').to_string())
        .filter(|l| !l.is_empty())
        .collect();
    dirs.sort_by_key(|a| a.to_lowercase());
    Ok(dirs)
}

/// Quick reachability check on an rclone remote (`rclone about` or `rclone lsf`).
pub fn test_remote(override_bin: &str, remote: &str) -> Result<String> {
    test_remote_with_env(override_bin, remote, &[])
}

pub fn test_remote_with_env(
    override_bin: &str,
    remote: &str,
    extra_env: &[(String, String)],
) -> Result<String> {
    let remote = remote.trim().trim_end_matches(':');
    let target = format!("{remote}:");
    let mut about_cmd = Command::new(binary(override_bin));
    about_cmd
        .args(["about", &target, "--json"])
        .stdin(Stdio::null());
    for (k, v) in extra_env {
        about_cmd.env(k, v);
    }
    let about = about_cmd.output()?;
    if about.status.success() {
        if let Ok(v) = serde_json::from_slice::<Value>(&about.stdout) {
            if let (Some(used), Some(total)) = (
                v.get("used").and_then(|x| x.as_u64()),
                v.get("total").and_then(|x| x.as_u64()),
            ) {
                return Ok(format!(
                    "Connected ({} used of {})",
                    human_bytes(used),
                    human_bytes(total)
                ));
            }
            if let Some(used) = v.get("used").and_then(|x| x.as_u64()) {
                return Ok(format!("Connected ({} used)", human_bytes(used)));
            }
        }
        return Ok("Connected".into());
    }
    let mut lsf_cmd = Command::new(binary(override_bin));
    lsf_cmd
        .args(["lsf", "--dirs-only", "--max-depth", "1", &target])
        .stdin(Stdio::null());
    for (k, v) in extra_env {
        lsf_cmd.env(k, v);
    }
    let lsf = lsf_cmd.output()?;
    if lsf.status.success() {
        let n = String::from_utf8_lossy(&lsf.stdout)
            .lines()
            .filter(|l| !l.trim().is_empty())
            .count();
        return Ok(format!(
            "Connected ({n} top-level folder{})",
            if n == 1 { "" } else { "s" }
        ));
    }
    let err = String::from_utf8_lossy(&lsf.stderr);
    let msg = err
        .lines()
        .rev()
        .find(|l| !l.trim().is_empty() && !l.contains("NOTICE"))
        .unwrap_or("Remote did not respond");
    bail!("{}", msg.trim())
}

pub fn human_bytes(bytes: u64) -> String {
    const UNITS: &[&str] = &["B", "KiB", "MiB", "GiB", "TiB", "PiB"];
    let mut n = bytes as f64;
    let mut idx = 0;
    while n >= 1024.0 && idx + 1 < UNITS.len() {
        n /= 1024.0;
        idx += 1;
    }
    if idx == 0 {
        format!("{bytes} B")
    } else {
        format!("{n:.1} {}", UNITS[idx])
    }
}
