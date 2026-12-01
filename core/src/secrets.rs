//! Cross-platform repository password storage:
//! - Linux: Hearth's Secret Service keyring (oo7) with 0600 local fallback
//! - macOS: macOS Keychain via `/usr/bin/security` with 0600 local fallback
//! - Windows: local restricted secret file fallback (or password-file / env)
//!
//! All keyring operations are serialized and cached in-process so concurrent
//! background status refreshes and restic operations never race `oo7` D-Bus
//! Secret Service handshakes.

use crate::config::Repo;
use crate::paths;
use anyhow::{anyhow, bail, Context, Result};
use parking_lot::Mutex;
use std::collections::HashMap;
use std::fs;
use std::path::PathBuf;
use std::sync::OnceLock;

const SERVICE: &str = "cairn";

static KEYRING_LOCK: OnceLock<Mutex<()>> = OnceLock::new();
static PW_CACHE: OnceLock<Mutex<HashMap<String, String>>> = OnceLock::new();

fn lock_keyring() -> parking_lot::MutexGuard<'static, ()> {
    KEYRING_LOCK.get_or_init(|| Mutex::new(())).lock()
}

fn cache() -> &'static Mutex<HashMap<String, String>> {
    PW_CACHE.get_or_init(|| Mutex::new(HashMap::new()))
}

fn keyring_disabled() -> bool {
    std::env::var_os("CAIRN_NO_KEYRING").is_some()
        || std::env::var("DBUS_SESSION_BUS_ADDRESS")
            .map(|v| v == "disabled:")
            .unwrap_or(false)
}

fn fallback_path(repo_id: &str) -> PathBuf {
    paths::secrets_dir().join(format!("{repo_id}.key"))
}

fn read_fallback(repo_id: &str) -> Option<String> {
    fs::read_to_string(fallback_path(repo_id))
        .ok()
        .map(|s| s.trim_end_matches(&['\r', '\n'][..]).to_string())
        .filter(|s| !s.is_empty())
}

fn write_fallback(repo_id: &str, password: &str) -> Result<()> {
    let dir = paths::secrets_dir();
    fs::create_dir_all(&dir)?;
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let _ = fs::set_permissions(&dir, fs::Permissions::from_mode(0o700));
    }
    let p = fallback_path(repo_id);
    fs::write(&p, password)?;
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let _ = fs::set_permissions(&p, fs::Permissions::from_mode(0o600));
    }
    Ok(())
}

fn delete_fallback(repo_id: &str) {
    let _ = fs::remove_file(fallback_path(repo_id));
}

/// Open the keyring. `oo7::Keyring::new()` asks ashpd whether the app is
/// sandboxed, and ashpd also answers yes when `GTK_USE_PORTAL=1` is set,
/// which Hearth sets session-wide for GTK 3's portal file chooser. oo7 then
/// opens the portal-backed file keyring instead of the Secret Service and
/// fails with "Incorrect secret". Only a real Flatpak or Snap gets the
/// portal path; everything else talks to the Secret Service directly.
#[cfg(target_os = "linux")]
async fn open_keyring() -> oo7::Result<oo7::Keyring> {
    let really_sandboxed = std::path::Path::new("/.flatpak-info").exists()
        || std::env::var_os("SNAP").is_some();
    if really_sandboxed {
        return oo7::Keyring::new().await;
    }
    let service = oo7::dbus::Service::new().await?;
    Ok(oo7::Keyring::DBus(service.default_collection().await?))
}

#[cfg(target_os = "linux")]
fn keyring_store_once(repo_id: &str, label: &str, password: &str) -> Result<()> {
    futures_lite::future::block_on(async {
        let kr = open_keyring().await?;
        let attrs = HashMap::from([("service", SERVICE), ("repo", repo_id)]);
        kr.create_item(
            &format!("Cairn repository: {label}"),
            &attrs,
            password.as_bytes(),
            true,
        )
        .await?;
        Ok::<(), oo7::Error>(())
    })
    .map_err(|e| anyhow!("keyring: {e}"))
}

#[cfg(target_os = "linux")]
fn keyring_get_once(repo_id: &str) -> Result<Option<String>> {
    futures_lite::future::block_on(async {
        let kr = open_keyring().await?;
        let attrs = HashMap::from([("service", SERVICE), ("repo", repo_id)]);
        let items = kr.search_items(&attrs).await?;
        if let Some(item) = items.first() {
            let secret = item.secret().await?;
            let s = String::from_utf8_lossy(secret.as_bytes()).into_owned();
            return Ok::<Option<String>, oo7::Error>(Some(s));
        }
        Ok(None)
    })
    .map_err(|e| anyhow!("keyring: {e}"))
}

#[cfg(target_os = "linux")]
fn keyring_delete_once(repo_id: &str) -> Result<()> {
    futures_lite::future::block_on(async {
        let kr = open_keyring().await?;
        let attrs = HashMap::from([("service", SERVICE), ("repo", repo_id)]);
        kr.delete(&attrs).await?;
        Ok::<(), oo7::Error>(())
    })
    .map_err(|e| anyhow!("keyring: {e}"))
}

#[cfg(target_os = "macos")]
fn keyring_store_once(repo_id: &str, label: &str, password: &str) -> Result<()> {
    let st = std::process::Command::new("/usr/bin/security")
        .args([
            "add-generic-password",
            "-U",
            "-s",
            SERVICE,
            "-a",
            repo_id,
            "-l",
            &format!("Cairn repository: {label}"),
            "-w",
            password,
        ])
        .status()?;
    if !st.success() {
        bail!("macOS Keychain store failed");
    }
    Ok(())
}

#[cfg(target_os = "macos")]
fn keyring_get_once(repo_id: &str) -> Result<Option<String>> {
    let out = std::process::Command::new("/usr/bin/security")
        .args(["find-generic-password", "-s", SERVICE, "-a", repo_id, "-w"])
        .output()?;
    if !out.status.success() {
        return Ok(None);
    }
    let s = String::from_utf8_lossy(&out.stdout)
        .trim_end_matches(&['\r', '\n'][..])
        .to_string();
    Ok(if s.is_empty() { None } else { Some(s) })
}

#[cfg(target_os = "macos")]
fn keyring_delete_once(repo_id: &str) -> Result<()> {
    let _ = std::process::Command::new("/usr/bin/security")
        .args(["delete-generic-password", "-s", SERVICE, "-a", repo_id])
        .status();
    Ok(())
}

#[cfg(not(any(target_os = "linux", target_os = "macos")))]
fn keyring_store_once(_repo_id: &str, _label: &str, _password: &str) -> Result<()> {
    bail!("OS keyring unavailable on this platform")
}

#[cfg(not(any(target_os = "linux", target_os = "macos")))]
fn keyring_get_once(_repo_id: &str) -> Result<Option<String>> {
    Ok(None)
}

#[cfg(not(any(target_os = "linux", target_os = "macos")))]
fn keyring_delete_once(_repo_id: &str) -> Result<()> {
    Ok(())
}

fn keyring_store(repo_id: &str, label: &str, password: &str) -> Result<()> {
    let _g = lock_keyring();
    keyring_store_once(repo_id, label, password)
        .or_else(|_| keyring_store_once(repo_id, label, password))
}

fn keyring_get(repo_id: &str) -> Result<Option<String>> {
    let _g = lock_keyring();
    keyring_get_once(repo_id).or_else(|_| {
        std::thread::sleep(std::time::Duration::from_millis(80));
        keyring_get_once(repo_id)
    })
}

fn keyring_delete(repo_id: &str) -> Result<()> {
    let _g = lock_keyring();
    keyring_delete_once(repo_id)
}

pub fn save_password(repo_id: &str, label: &str, password: &str) -> Result<()> {
    if password.is_empty() {
        bail!("Repository password cannot be empty.");
    }
    cache()
        .lock()
        .insert(repo_id.to_string(), password.to_string());
    if !keyring_disabled() && keyring_store(repo_id, label, password).is_ok() {
        delete_fallback(repo_id);
        return Ok(());
    }
    write_fallback(repo_id, password)
}

pub fn get_password(repo: &Repo) -> Result<String> {
    match repo.password_source.as_str() {
        "file" => {
            if repo.password_file.trim().is_empty() {
                bail!("No password file configured for repository '{}'.", repo.name);
            }
            let raw = fs::read_to_string(&repo.password_file)
                .with_context(|| format!("reading password file {}", repo.password_file))?;
            let pw = raw.trim_end_matches(&['\r', '\n'][..]).to_string();
            if pw.is_empty() {
                bail!("Password file {} is empty.", repo.password_file);
            }
            Ok(pw)
        }
        "env" => std::env::var("RESTIC_PASSWORD")
            .or_else(|_| {
                repo.env
                    .get("RESTIC_PASSWORD")
                    .cloned()
                    .ok_or(std::env::VarError::NotPresent)
            })
            .map_err(|_| anyhow!("RESTIC_PASSWORD is not set for repository '{}'.", repo.name)),
        _ => {
            if let Some(pw) = cache().lock().get(&repo.id).cloned() {
                if !pw.is_empty() {
                    return Ok(pw);
                }
            }
            let mut kr_err: Option<anyhow::Error> = None;
            if !keyring_disabled() {
                match keyring_get(&repo.id) {
                    Ok(Some(pw)) if !pw.is_empty() => {
                        cache().lock().insert(repo.id.clone(), pw.clone());
                        return Ok(pw);
                    }
                    Ok(_) => {}
                    Err(e) => kr_err = Some(e),
                }
            }
            if let Some(pw) = read_fallback(&repo.id) {
                cache().lock().insert(repo.id.clone(), pw.clone());
                return Ok(pw);
            }
            if let Some(e) = kr_err {
                bail!(
                    "Couldn't read password for '{}' from system keyring ({e}).",
                    repo.name
                );
            }
            bail!(
                "No password stored for repository '{}'. Edit the repository to set its password.",
                repo.name
            )
        }
    }
}

pub fn has_password(repo: &Repo) -> bool {
    match repo.password_source.as_str() {
        "file" => !repo.password_file.trim().is_empty() && PathBuf::from(&repo.password_file).exists(),
        "env" => std::env::var_os("RESTIC_PASSWORD").is_some() || repo.env.contains_key("RESTIC_PASSWORD"),
        _ => {
            if cache().lock().contains_key(&repo.id) || read_fallback(&repo.id).is_some() {
                return true;
            }
            get_password(repo).is_ok()
        }
    }
}

pub fn delete_password(repo_id: &str) {
    cache().lock().remove(repo_id);
    if !keyring_disabled() {
        let _ = keyring_delete(repo_id);
    }
    delete_fallback(repo_id);
}

pub fn generate_password() -> String {
    const ALPHABET: &[u8] = b"ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";
    let mut bytes = [0u8; 24];
    let _ = getrandom::getrandom(&mut bytes);
    let mut out = String::with_capacity(27);
    for (i, b) in bytes.iter().enumerate() {
        if i > 0 && i % 6 == 0 {
            out.push('-');
        }
        out.push(ALPHABET[(*b as usize) % ALPHABET.len()] as char);
    }
    out
}
