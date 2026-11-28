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

All release binaries, installers, and `SHA256SUMS.txt` are published on the [GitHub Releases](https://github.com/benwbooth/cairn/releases/latest) page.

### Nix / NixOS (Flake)

Run directly without installing:

```bash
nix run github:benwbooth/cairn
```

Or add Cairn to your `flake.nix`:

```nix
{
  inputs.cairn.url = "github:benwbooth/cairn";
  # Add inputs.cairn.packages.${system}.default to environment.systemPackages or home.packages
}
```

The Nix package includes both `cairn` (GUI + CLI) and `cairn-cli`, wrapped with `restic`, `rclone`, and `btrfs-progs`.

### macOS (Homebrew Cask or DMG)

Install via Homebrew (Apple Silicon & Intel, bundles `cairn`, `cairn-cli`, `restic`, and `rclone`):

```bash
brew install --cask benwbooth/tap/cairn
```

Or download `Cairn-<version>-macos-arm64.dmg` (Apple Silicon) or `Cairn-<version>-macos-x86_64.dmg` (Intel) from [Releases](https://github.com/benwbooth/cairn/releases/latest) and drag **Cairn.app** to **Applications**.

### Windows (Installer or Portable ZIP)

Download from [Releases](https://github.com/benwbooth/cairn/releases/latest):

- **Installer**: `Cairn-<version>-windows-x64-setup.exe` (per-user install by default, no admin required)
- **Portable**: `Cairn-<version>-windows-x64-portable.zip` (unzip and run `cairn.exe` or `cairn-cli.exe`)

Both packages bundle Qt 6, the Visual C++ runtime, `cairn-cli.exe`, `restic.exe`, and `rclone.exe`.

### Linux (AppImage or Flatpak)

- **AppImage**: Download `Cairn-<version>-x86_64.AppImage`, make it executable, and run:
  ```bash
  chmod +x Cairn-*-x86_64.AppImage
  ./Cairn-*-x86_64.AppImage
  ```
- **Flatpak (Repo — auto-updates)**:
  ```bash
  flatpak install --user https://benwbooth.github.io/cairn/flatpak/cairn.flatpakref
  flatpak run io.github.benwbooth.Cairn
  ```
  Or download the offline `Cairn-<version>-x86_64.flatpak` bundle from [Releases](https://github.com/benwbooth/cairn/releases/latest) and run `flatpak install --user Cairn-*-x86_64.flatpak`.

### Standalone CLI (`cairn-cli`)

Zero-Qt, zero-dependency binaries for headless servers, SSH sessions, NixOS, and scripts:

```bash
# Linux x86_64 (100% static musl binary — runs directly on NixOS and any distro)
curl -fsSL -o ~/.local/bin/cairn-cli \
  https://github.com/benwbooth/cairn/releases/latest/download/cairn-cli-<version>-linux-x86_64
chmod +x ~/.local/bin/cairn-cli
cairn-cli status
```

Also available for `linux-aarch64` (static musl), `macos-arm64`, `macos-x86_64`, and `windows-x64.exe`.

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
