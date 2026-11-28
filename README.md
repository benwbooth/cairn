<p align="center">
  <img src="icons/cairn.svg" width="84" height="84" alt="Cairn logo" />
</p>

<h1 align="center">Cairn</h1>

<p align="center">
  <strong>Encrypted restic, rclone, and Btrfs backup &amp; snapshot manager.</strong><br/>
  Native Rust + Qt Quick desktop app, zero-dependency static CLI, and native OS timers with zero idle RAM.
</p>

<p align="center">
  <a href="https://github.com/benwbooth/cairn/releases/latest"><img src="https://img.shields.io/github/v/release/benwbooth/cairn?style=flat-square" alt="Latest release" /></a>
  <a href="https://github.com/benwbooth/cairn/actions/workflows/release.yml"><img src="https://img.shields.io/github/actions/workflow/status/benwbooth/cairn/release.yml?style=flat-square&label=release%20build" alt="Release build" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue?style=flat-square" alt="MIT License" /></a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/screenshots/overview-dark.png" />
    <source media="(prefers-color-scheme: light)" srcset="docs/screenshots/overview-light.png" />
    <img src="docs/screenshots/overview-dark.png" alt="Cairn Overview" width="100%" />
  </picture>
</p>

---

## Highlights

- **Self-Contained Releases (Zero External Dependencies)** — Official `restic` and `rclone` binaries are bundled directly in the Windows installer & portable zip, macOS `.dmg` / Homebrew cask, Linux AppImage, Flatpak, and Nix flake. Download and back up immediately.
- **Any Destination, Zero Config Friction** — Back up to local drives, NAS/SFTP, S3, Backblaze B2, REST servers, any configured **rclone** remote (with interactive bucket & folder browsing and existing-repo auto-detection), or directly to **Google Drive** via Hearth Internet Accounts (ephemeral OAuth token proxy without touching `rclone.conf`).
- **Backrest-Style Plans & GFS Retention** — Configure source folders, smart exclusion presets (`node_modules`, Rust `target/`, caches, `CACHEDIR.TAG`), pre/post hooks, and Grandfather-Father-Son retention (`keep-last`, `hourly`, `daily`, `weekly`, `monthly`, `yearly`), plus scheduled repository `prune` and integrity `check` jobs.
- **Fast Collapsible Tree Browse & Restore** — Expand folders lazily on demand, click a folder to select/deselect everything underneath with tri-state checkboxes, `Shift+Click` to select file ranges, or click **Open in Files**. On Linux (and macOS with macFUSE / FUSE-T), Cairn keeps a persistent read-only `restic mount --no-lock` alive per repository so subfolder expansions are instant (~5–20 ms), falling back cleanly to `restic ls --no-lock` on Windows or systems without FUSE.
- **Native OS Timers (Zero Background Daemon)** — Scheduled backups run directly through your operating system's native scheduler with zero idle memory when Cairn is closed:
  - **Linux**: `systemd --user` timers (`~/.config/systemd/user/cairn-*.{timer,service}`) with `Persistent=true` catch-up and idle CPU/I/O priority.
  - **macOS**: `launchd` LaunchAgents (`~/Library/LaunchAgents/io.github.benwbooth.cairn-*.plist`).
  - **Windows**: Windows Task Scheduler (`\Cairn\cairn-*`) with `StartWhenAvailable` missed-backup catch-up.
- **Local Btrfs Snapshots (Linux)** — Auto-detects mounted Btrfs subvolumes, schedules instant read-only snapshots with GFS retention, browses files directly, and restores via Copy-on-Write (`cp -a --reflink=auto`) or writable subvolume clones.
- **Standalone Static CLI (`cairn-cli`)** — Full-featured pure-Rust CLI with zero Qt dependencies. Linux release binaries are statically linked against `musl`, so they run directly on **NixOS**, Ubuntu, Fedora, Arch, Alpine, and headless servers.

---

## Screenshots

| Backup Plans & Retention | Cloud Repositories & Deduplication |
| :---: | :---: |
| ![Backup Plan](docs/screenshots/plan-dark.png) | ![Repository](docs/screenshots/repo-dark.png) |

| Local Btrfs Snapshots (Linux) | Light Mode |
| :---: | :---: |
| ![Btrfs Snapshots](docs/screenshots/btrfs-dark.png) | ![Light Overview](docs/screenshots/overview-light.png) |

---

## Installation

All release artifacts and `SHA256SUMS.txt` are published on the [GitHub Releases](https://github.com/benwbooth/cairn/releases/latest) page. Every desktop package bundles **`restic`**, **`rclone`**, and **`cairn-cli`** — no extra tools required.

| Platform | Recommended | Direct Downloads |
| :--- | :--- | :--- |
| **Linux (Flatpak)** | `flatpak install --user https://benwbooth.github.io/cairn/flatpak/cairn.flatpakref` | `Cairn-<ver>-x86_64.flatpak` |
| **Linux (AppImage)** | Download & run `Cairn-<ver>-x86_64.AppImage` | `Cairn-<ver>-x86_64.AppImage` |
| **Nix / NixOS** | `nix run github:benwbooth/cairn` | Flake (`github:benwbooth/cairn`) |
| **macOS** | `brew install --cask benwbooth/tap/cairn` | `Cairn-<ver>-macos-{arm64,x86_64}.dmg` |
| **Windows** | `Cairn-<ver>-windows-x64-setup.exe` | Installer `.exe` & `portable.zip` |
| **Standalone CLI** | Static `cairn-cli` (zero Qt/libc deps; runs directly on NixOS) | `cairn-cli-<ver>-{linux,macos,windows}-*` |

### Linux — Flatpak (Auto-Updating Repo or Offline Bundle)

Install directly from Cairn's GitHub Pages Flatpak repository (includes automatic updates via `flatpak update`, plus bundled `restic`, `rclone`, and `cairn-cli`):

```bash
flatpak install --user https://benwbooth.github.io/cairn/flatpak/cairn.flatpakref
flatpak run io.github.benwbooth.Cairn
```

Or add the remote first:

```bash
flatpak remote-add --user --if-not-exists cairn https://benwbooth.github.io/cairn/flatpak/cairn.flatpakrepo
flatpak install --user cairn io.github.benwbooth.Cairn
```

For offline installation, download `Cairn-<version>-x86_64.flatpak` from [Releases](https://github.com/benwbooth/cairn/releases/latest) and run:

```bash
flatpak install --user ./Cairn-*-x86_64.flatpak
```

### Linux — AppImage

Download `Cairn-<version>-x86_64.AppImage` from [Releases](https://github.com/benwbooth/cairn/releases/latest) (self-contained with Qt 6, `cairn-cli`, `restic`, and `rclone`):

```bash
chmod +x Cairn-*-x86_64.AppImage
./Cairn-*-x86_64.AppImage
```

### Nix / NixOS (Flake)

Run directly without installing:

```bash
nix run github:benwbooth/cairn
```

Install into your user profile:

```bash
nix profile install github:benwbooth/cairn
```

Or add Cairn to your `flake.nix` (NixOS or Home Manager):

```nix
{
  inputs.cairn.url = "github:benwbooth/cairn";

  # Then add to environment.systemPackages or home.packages:
  # inputs.cairn.packages.${pkgs.stdenv.hostPlatform.system}.default
}
```

The Nix package installs both `cairn` (GUI + CLI) and `cairn-cli`, wrapped with `restic`, `rclone`, and `btrfs-progs`.

### macOS — Homebrew Cask or DMG

Install via Homebrew (automatically selects Apple Silicon `arm64` or Intel `x86_64`, clears Gatekeeper quarantine, links `cairn` & `cairn-cli` onto `PATH`, and bundles `restic` & `rclone`):

```bash
brew install --cask benwbooth/tap/cairn
```

To upgrade later:

```bash
brew upgrade --cask cairn
```

**Manual `.dmg` install:** Download `Cairn-<version>-macos-arm64.dmg` (Apple Silicon) or `Cairn-<version>-macos-x86_64.dmg` (Intel) from [Releases](https://github.com/benwbooth/cairn/releases/latest) and drag **Cairn.app** to **Applications**. Because the bundle is ad-hoc signed rather than Apple-notarized, clear quarantine once after copying:

```bash
xattr -dr com.apple.quarantine /Applications/Cairn.app
```

> **Optional instant FUSE browsing on macOS:** If you have [macFUSE](https://macfuse.github.io/) or [FUSE-T](https://www.fuse-t.org/) installed (`brew install --cask macfuse` or `brew install macos-fuse-t/homebrew-cask/fuse-t`), Cairn automatically uses persistent read-only `restic mount` for instant snapshot tree browsing and **Open in Finder**; otherwise it falls back cleanly to `restic ls --no-lock`.

### Windows — Installer (`.exe`) or Portable ZIP

Download from [Releases](https://github.com/benwbooth/cairn/releases/latest):

- **Installer**: `Cairn-<version>-windows-x64-setup.exe` — installs per-user by default (no administrator prompt required; option to install for all users). If Windows SmartScreen warns about an unsigned publisher, click **More info → Run anyway**.
- **Portable**: `Cairn-<version>-windows-x64-portable.zip` — extract anywhere and run `cairn.exe` (GUI) or `cairn-cli.exe` (PowerShell / cmd).

Both Windows packages are completely self-contained and bundle Qt 6, the Visual C++ runtime, `cairn-cli.exe`, `restic.exe`, and `rclone.exe`. Scheduled plans register natively in **Windows Task Scheduler** (`\Cairn\cairn-*`) with missed-backup catch-up (`StartWhenAvailable`).

### Standalone CLI (`cairn-cli`)

Pure-Rust CLI with zero Qt dependencies — ideal for headless servers, SSH sessions, NixOS, containers, and automation. Linux builds are **100% statically linked (`musl`)**, so they run directly on **NixOS** and any Linux distribution with zero shared-library requirements:

```bash
# Linux x86_64 (static musl — works directly on NixOS & any distro)
VER=0.1.0
curl -fsSL -o ~/.local/bin/cairn-cli \
  "https://github.com/benwbooth/cairn/releases/download/v${VER}/cairn-cli-${VER}-linux-x86_64"
chmod +x ~/.local/bin/cairn-cli
cairn-cli --version

# Linux aarch64 / ARM64 (static musl)
curl -fsSL -o ~/.local/bin/cairn-cli \
  "https://github.com/benwbooth/cairn/releases/download/v${VER}/cairn-cli-${VER}-linux-aarch64"
chmod +x ~/.local/bin/cairn-cli

# macOS (Apple Silicon: arm64, Intel: x86_64)
curl -fsSL -o /usr/local/bin/cairn-cli \
  "https://github.com/benwbooth/cairn/releases/download/v${VER}/cairn-cli-${VER}-macos-arm64"
chmod +x /usr/local/bin/cairn-cli
```

```powershell
# Windows x64 (PowerShell)
$ver = "0.1.0"
Invoke-WebRequest -Uri "https://github.com/benwbooth/cairn/releases/download/v$ver/cairn-cli-$ver-windows-x64.exe" -OutFile "$HOME\cairn-cli.exe"
.\cairn-cli.exe status
```

To verify any download against `SHA256SUMS.txt`:

```bash
sha256sum -c --ignore-missing SHA256SUMS.txt
```

---

## Platform Support Matrix

| Feature | Linux | macOS | Windows |
| :--- | :--- | :--- | :--- |
| Native Desktop UI (Rust + Qt Quick) | Wayland & X11 (+ Hearth Global Menu) | Apple Silicon & Intel (`.dmg` / Homebrew) | x64 Installer & Portable ZIP |
| Bundled `restic` & `rclone` | AppImage, Flatpak, Nix Flake | `.app` bundle / Homebrew | Installer & Portable ZIP |
| Native Scheduled Timers | `systemd --user` timers | `launchd` LaunchAgents | Windows Task Scheduler |
| Password Storage | Secret Service (`oo7`) + `0600` fallback | macOS Keychain + `0600` fallback | Restricted local secret store / password file |
| Fast FUSE Snapshot Browsing | Built-in (`restic mount` via `/dev/fuse`) | Auto-enabled if macFUSE or FUSE-T is installed; falls back to `restic ls` | `restic ls --no-lock` fallback |
| Btrfs Subvolume Snapshots | Native (`btrfs-progs` + CoW restore) | — | — |
| Hearth Internet Accounts (Google Drive) | Native D-Bus integration | — | — |

---

## CLI Quick Reference

Every action in the desktop app is also available via `cairn` or the standalone `cairn-cli`:

```bash
# Overview of repositories, backup plans, active runs, and native timers
cairn-cli status
cairn-cli status --json

# Manage repositories
cairn-cli repos
cairn-cli repo add --name "Backblaze B2" --rclone "b2:my-bucket/cairn" --init
cairn-cli repo test b2
cairn-cli repo stats b2

# Manage backup plans & run backups
cairn-cli plans
cairn-cli plan add --name "Documents" --repo b2 --path ~/Documents --schedule daily --time 02:00
cairn-cli run documents
cairn-cli run --dry-run documents

# Browse snapshots & restore files
cairn-cli snapshots b2
cairn-cli ls b2 <snapshot-id> /home/user/Documents
cairn-cli restore b2 <snapshot-id> --target /tmp/restore --include /home/user/Documents/notes.md

# Maintenance & history
cairn-cli forget documents
cairn-cli prune b2
cairn-cli check b2
cairn-cli history --limit 20
cairn-cli history clear --errors

# Sync native OS timers (systemd / launchd / Task Scheduler)
cairn-cli timers list
cairn-cli timers sync

# Run any raw restic command with Cairn's stored credentials & rclone/Hearth env
cairn-cli restic b2 -- snapshots --compact

# Local Btrfs snapshots (Linux)
cairn-cli btrfs list
cairn-cli btrfs snap home-hourly
```

---

## Architecture

- **`core/` (`cairn-core` + `cairn-cli`)** — Pure Rust backup engine with zero Qt dependencies: `restic` JSON streaming runner, `rclone` + Hearth Internet Accounts OAuth proxy, persistent FUSE mount manager, SQLite history & snapshot cache (`rusqlite` bundled), cross-platform keyring, native OS timer generators (`systemd`, `launchd`, Windows Task Scheduler), Btrfs manager, and the standalone CLI.
- **`src/` + `qml/` + `cpp/` (`cairn`)** — Native Qt 6 / Qt Quick desktop interface via `cxx-qt`, using native FreeType text rendering, adaptive light/dark glass styling, desktop global menu export, and a shared live-operation progress watcher so backups started by OS timers or the CLI appear live in the GUI.

---

## Building from Source

### With Nix (Recommended on Linux)

```bash
git clone https://github.com/benwbooth/cairn.git
cd cairn
nix develop -c cargo test -p cairn-core
nix develop -c cargo run
```

### Without Nix (Linux, macOS, Windows)

Requires Rust (stable) and Qt 6 (`qtbase`, `qtdeclarative`, `qtsvg`; plus `qtwayland` on Linux):

```bash
# Build both GUI and standalone CLI
cargo build --release --locked

# Or build only the zero-Qt CLI
cargo build --release --locked -p cairn-core --bin cairn-cli
```

To try the UI with sample data without touching your real config or repositories:

```bash
CAIRN_DEMO=1 CAIRN_CONFIG_DIR=/tmp/cairn-demo-cfg CAIRN_STATE_DIR=/tmp/cairn-demo-state cargo run
```

---

## License

[MIT](LICENSE)
