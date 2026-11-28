//! Hearth Internet Accounts (`io.github.benwbooth.Accounts`) integration for
//! Google Drive — modeled on Canopy's `hearth.rs`.
//!
//! Discovers Google accounts already signed in through Hearth's Settings ›
//! Internet Accounts, fetches fresh OAuth2 access tokens over session D-Bus,
//! and exposes them to restic/rclone via ephemeral `RCLONE_CONFIG_HEARTHGDRIVE_*`
//! environment variables backed by a loopback token-refresh endpoint so even
//! multi-hour backups never expire and `~/.config/rclone/rclone.conf` stays untouched.

use anyhow::{anyhow, bail, Result};
use chrono::{Duration, Utc};
use serde::{Deserialize, Serialize};
use serde_json::{json, Value};
use std::io::{Read, Write};
use std::net::TcpListener;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Arc;

#[cfg(target_os = "linux")]
pub const NAME: &str = "io.github.benwbooth.Accounts";
#[cfg(target_os = "linux")]
pub const PATH: &str = "/io/github/benwbooth/Accounts";
#[cfg(target_os = "linux")]
pub const IFACE: &str = "io.github.benwbooth.Accounts1";

/// Virtual rclone remote name used for Hearth Google Drive repositories.
pub const VIRTUAL_REMOTE: &str = "hearthgdrive";

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct HearthGoogleAccount {
    pub id: String,
    pub email: String,
    pub name: String,
    pub can_sync: bool,
    pub can_drive: bool,
    pub signed_out: bool,
    pub error: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct HearthAccountsOverview {
    pub available: bool,
    pub google_registered: bool,
    pub google_accounts: Vec<HearthGoogleAccount>,
}

pub fn overview() -> HearthAccountsOverview {
    if std::env::var_os("CAIRN_DEMO").is_some() {
        return HearthAccountsOverview {
            available: true,
            google_registered: true,
            google_accounts: vec![HearthGoogleAccount {
                id: "demo-google-1".into(),
                email: "benwbooth@gmail.com".into(),
                name: "benwbooth@gmail.com".into(),
                can_sync: true,
                can_drive: true,
                signed_out: false,
                error: String::new(),
            }],
        };
    }

    #[cfg(not(target_os = "linux"))]
    {
        HearthAccountsOverview {
            available: false,
            google_registered: false,
            google_accounts: Vec::new(),
        }
    }

    #[cfg(target_os = "linux")]
    {
        if !available() {
            return HearthAccountsOverview {
                available: false,
                google_registered: false,
                google_accounts: Vec::new(),
            };
        }
        let google_registered = google_client_id().is_some();
        let google_accounts = google_accounts().unwrap_or_default();
        HearthAccountsOverview {
            available: true,
            google_registered,
            google_accounts,
        }
    }
}

#[cfg(target_os = "linux")]
fn session_conn() -> Option<zbus::blocking::Connection> {
    if std::env::var_os("CAIRN_NO_HEARTH").is_some()
        || std::env::var("DBUS_SESSION_BUS_ADDRESS")
            .map(|v| v == "disabled:")
            .unwrap_or(false)
    {
        return None;
    }
    zbus::blocking::Connection::session().ok()
}

#[cfg(target_os = "linux")]
pub fn available() -> bool {
    let Some(c) = session_conn() else {
        return false;
    };
    if c.call_method(
        Some("org.freedesktop.DBus"),
        "/org/freedesktop/DBus",
        Some("org.freedesktop.DBus"),
        "NameHasOwner",
        &(NAME,),
    )
    .ok()
    .and_then(|r| r.body().deserialize::<bool>().ok())
        == Some(true)
    {
        return true;
    }
    c.call_method(
        Some("org.freedesktop.DBus"),
        "/org/freedesktop/DBus",
        Some("org.freedesktop.DBus"),
        "ListActivatableNames",
        &(),
    )
    .ok()
    .and_then(|r| r.body().deserialize::<Vec<String>>().ok())
    .is_some_and(|v| v.iter().any(|n| n == NAME))
}

#[cfg(target_os = "linux")]
fn dbus_call<B>(method: &str, body: &B) -> Result<String>
where
    B: serde::Serialize + zbus::zvariant::DynamicType,
{
    let c = session_conn().ok_or_else(|| anyhow!("No session D-Bus connection"))?;
    let m = c
        .call_method(Some(NAME), PATH, Some(IFACE), method, body)
        .map_err(|e| match e {
            zbus::Error::MethodError(name, detail, _) => {
                let msg = detail.unwrap_or_else(|| name.to_string());
                match name.as_str().rsplit('.').next().unwrap_or("") {
                    "SignedOut" => anyhow!("Google account signed out — sign in again in Hearth Settings. ({msg})"),
                    "NotAllowed" => anyhow!("Google account lacks Drive permission — sign in again and allow Google Drive access. ({msg})"),
                    _ => anyhow!("Hearth Internet Accounts: {msg}"),
                }
            }
            other => anyhow!("Hearth Internet Accounts didn't answer: {other}"),
        })?;
    Ok(m.body().deserialize::<String>()?)
}

#[cfg(target_os = "linux")]
pub fn google_accounts() -> Result<Vec<HearthGoogleAccount>> {
    let raw = dbus_call("List", &())?;
    let arr: Vec<Value> = serde_json::from_str(&raw)?;
    let mut out = Vec::new();
    for a in arr {
        if a["kind"].as_str() != Some("google") {
            continue;
        }
        let uses: Vec<String> = a["uses"]
            .as_array()
            .map(|u| {
                u.iter()
                    .filter_map(|x| x.as_str().map(str::to_string))
                    .collect()
            })
            .unwrap_or_default();
        let can_sync = uses.iter().any(|u| u == "sync");
        let can_drive = can_sync || uses.iter().any(|u| u == "drive");
        let email = a["email"].as_str().unwrap_or_default().to_string();
        let name = a["name"]
            .as_str()
            .filter(|s| !s.is_empty())
            .unwrap_or(&email)
            .to_string();
        out.push(HearthGoogleAccount {
            id: a["id"].as_str().unwrap_or_default().to_string(),
            email,
            name,
            can_sync,
            can_drive,
            signed_out: a["signed_out"].as_bool().unwrap_or(false),
            error: a["error"].as_str().unwrap_or_default().to_string(),
        });
    }
    Ok(out)
}

#[cfg(target_os = "linux")]
pub fn google_client_id() -> Option<String> {
    let raw = dbus_call("Registrations", &()).ok()?;
    let v: Value = serde_json::from_str(&raw).ok()?;
    v.pointer("/google/client_id")
        .and_then(|x| x.as_str())
        .filter(|s| !s.is_empty())
        .map(str::to_string)
}

#[cfg(not(target_os = "linux"))]
pub fn google_client_id() -> Option<String> {
    None
}

/// Request a fresh Google Drive access token from Hearth Internet Accounts.
/// Tries full Drive scope (`sync`) first, falling back to `drive`.
/// Returns `(access_token, expires_in_secs, rclone_scope)`.
pub fn access_token(account_id: &str) -> Result<(String, u64, String)> {
    #[cfg(not(target_os = "linux"))]
    {
        let _ = account_id;
        bail!("Hearth Internet Accounts is only available on Linux.");
    }
    #[cfg(target_os = "linux")]
    {
        let (raw, scope) = match dbus_call("AccessToken", &(account_id, "sync")) {
            Ok(r) => (r, "drive".to_string()),
            Err(sync_err) => match dbus_call("AccessToken", &(account_id, "drive")) {
                Ok(r) => (r, "drive.file".to_string()),
                Err(_) => return Err(sync_err),
            },
        };
        let v: Value = serde_json::from_str(&raw)?;
        let token = v["token"]
            .as_str()
            .filter(|s| !s.is_empty())
            .ok_or_else(|| anyhow!("Hearth Internet Accounts returned no access token"))?
            .to_string();
        let expires_in = v["expires_in"].as_u64().unwrap_or(600);
        Ok((token, expires_in, scope))
    }
}

pub fn sign_in_again(account_id: &str) -> Result<()> {
    #[cfg(not(target_os = "linux"))]
    {
        let _ = account_id;
        bail!("Hearth Internet Accounts is only available on Linux.");
    }
    #[cfg(target_os = "linux")]
    {
        dbus_call("SignIn", &("google", account_id)).map(|_| ())
    }
}

/// Ephemeral environment + loopback token-refresh proxy for running `rclone` /
/// `restic` against a Hearth Internet Accounts Google Drive without modifying
/// `~/.config/rclone/rclone.conf`.
pub struct HearthDriveEnv {
    envs: Vec<(String, String)>,
    stop: Arc<AtomicBool>,
    addr: std::net::SocketAddr,
}

impl HearthDriveEnv {
    pub fn start(account_id: &str) -> Result<Self> {
        if account_id.trim().is_empty() {
            bail!("No Hearth Google account selected.");
        }
        let (token, expires_in, scope) = access_token(account_id)?;
        let expiry = (Utc::now() + Duration::seconds(expires_in as i64)).to_rfc3339();

        let listener = TcpListener::bind("127.0.0.1:0")?;
        let addr = listener.local_addr()?;
        let stop = Arc::new(AtomicBool::new(false));
        let stop_bg = stop.clone();
        let acc_bg = account_id.to_string();

        let mut secret_bytes = [0u8; 16];
        let _ = getrandom::getrandom(&mut secret_bytes);
        let secret_path: String = secret_bytes.iter().map(|b| format!("{b:02x}")).collect();
        let expected_path = format!("/{secret_path}");

        std::thread::Builder::new()
            .name("cairn-hearth-token".into())
            .spawn(move || {
                for stream in listener.incoming().flatten() {
                    if stop_bg.load(Ordering::Relaxed) {
                        break;
                    }
                    let mut s = stream;
                    let _ = s.set_read_timeout(Some(std::time::Duration::from_secs(5)));
                    let mut buf = [0u8; 4096];
                    let n = s.read(&mut buf).unwrap_or(0);
                    let req = String::from_utf8_lossy(&buf[..n]);
                    let first = req.lines().next().unwrap_or("");
                    let path_ok = first
                        .split_whitespace()
                        .nth(1)
                        .map(|p| p == expected_path)
                        .unwrap_or(false);
                    if !path_ok {
                        let _ = write!(s, "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                        continue;
                    }
                    match access_token(&acc_bg) {
                        Ok((tok, exp, _)) => {
                            let body = json!({
                                "access_token": tok,
                                "token_type": "Bearer",
                                "expires_in": exp,
                            })
                            .to_string();
                            let _ = write!(
                                s,
                                "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{}",
                                body.len(),
                                body
                            );
                        }
                        Err(e) => {
                            let body = json!({
                                "error": "invalid_grant",
                                "error_description": e.to_string(),
                            })
                            .to_string();
                            let _ = write!(
                                s,
                                "HTTP/1.1 400 Bad Request\r\nContent-Type: application/json\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{}",
                                body.len(),
                                body
                            );
                        }
                    }
                }
            })
            .ok();

        let token_json = json!({
            "access_token": token,
            "token_type": "Bearer",
            "refresh_token": "hearth",
            "expiry": expiry,
        })
        .to_string();

        let mut envs = vec![
            ("RCLONE_CONFIG_HEARTHGDRIVE_TYPE".into(), "drive".into()),
            ("RCLONE_CONFIG_HEARTHGDRIVE_SCOPE".into(), scope),
            (
                "RCLONE_CONFIG_HEARTHGDRIVE_TOKEN_URL".into(),
                format!("http://{addr}/{secret_path}"),
            ),
            ("RCLONE_CONFIG_HEARTHGDRIVE_TOKEN".into(), token_json),
        ];
        if let Some(cid) = google_client_id() {
            envs.push(("RCLONE_CONFIG_HEARTHGDRIVE_CLIENT_ID".into(), cid));
            envs.push(("RCLONE_CONFIG_HEARTHGDRIVE_CLIENT_SECRET".into(), "hearth".into()));
        }

        Ok(HearthDriveEnv { envs, stop, addr })
    }

    pub fn env_vars(&self) -> &[(String, String)] {
        &self.envs
    }
}

impl Drop for HearthDriveEnv {
    fn drop(&mut self) {
        self.stop.store(true, Ordering::Relaxed);
        // Poke the listener once so the background thread exits promptly.
        let _ = std::net::TcpStream::connect(self.addr);
    }
}
