//! Cross-platform repository password storage:
//! - Linux: Hearth's Secret Service keyring (oo7) with 0600 local fallback
//! - macOS: macOS Keychain via `/usr/bin/security` with 0600 local fallback
//! - Windows: local restricted secret file fallback (or password-file / env)

use crate::config::Repo;
use crate::paths;
use anyhow::{anyhow, bail, Context, Result};
use std::fs;
use std::path::PathBuf;

const SERVICE: &str = "cairn";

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

#[cfg(target_os = "linux")]
fn keyring_store(repo_id: &str, label: &str, password: &str) -> Result<()> {
    use std::collections::HashMap;
    futures_lite::future::block_on(async {
        let kr = oo7::Keyring::new().await?;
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
fn keyring_get(repo_id: &str) -> Result<Option<String>> {
    use std::collections::HashMap;
    futures_lite::future::block_on(async {
        let kr = oo7::Keyring::new().await?;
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
fn keyring_delete(repo_id: &str) -> Result<()> {
    use std::collections::HashMap;
    futures_lite::future::block_on(async {
        let kr = oo7::Keyring::new().await?;
        let attrs = HashMap::from([("service", SERVICE), ("repo", repo_id)]);
        kr.delete(&attrs).await?;
        Ok::<(), oo7::Error>(())
    })
    .map_err(|e| anyhow!("keyring: {e}"))
}

#[cfg(target_os = "macos")]
fn keyring_store(repo_id: &str, label: &str, password: &str) -> Result<()> {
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
fn keyring_get(repo_id: &str) -> Result<Option<String>> {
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
fn keyring_delete(repo_id: &str) -> Result<()> {
    let _ = std::process::Command::new("/usr/bin/security")
        .args(["delete-generic-password", "-s", SERVICE, "-a", repo_id])
        .status();
    Ok(())
}

#[cfg(not(any(target_os = "linux", target_os = "macos")))]
fn keyring_store(_repo_id: &str, _label: &str, _password: &str) -> Result<()> {
    bail!("OS keyring unavailable on this platform")
}

#[cfg(not(any(target_os = "linux", target_os = "macos")))]
fn keyring_get(_repo_id: &str) -> Result<Option<String>> {
    Ok(None)
}

#[cfg(not(any(target_os = "linux", target_os = "macos")))]
fn keyring_delete(_repo_id: &str) -> Result<()> {
    Ok(())
}

pub fn save_password(repo_id: &str, label: &str, password: &str) -> Result<()> {
    if password.is_empty() {
        bail!("Repository password cannot be empty.");
    }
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
            if !keyring_disabled() {
                if let Ok(Some(pw)) = keyring_get(&repo.id) {
                    if !pw.is_empty() {
                        return Ok(pw);
                    }
                }
            }
            if let Some(pw) = read_fallback(&repo.id) {
                return Ok(pw);
            }
            bail!(
                "No password stored for repository '{}'. Edit the repository to set its password.",
                repo.name
            )
        }
    }
}

pub fn has_password(repo: &Repo) -> bool {
    get_password(repo).is_ok()
}

pub fn delete_password(repo_id: &str) {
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
