# Cairn

**A native backup & snapshot manager for Linux, macOS, and Windows — built on restic, Hearth's rclone Cloud Drives, Btrfs snapshots, and native scheduled timers (Rust + Qt Quick via cxx-qt).**

Cairn gives you everything [Backrest](https://github.com/garethgeorge/backrest) offers in a native desktop app with Hearth's macOS 26 / Liquid Glass theme, global menu bar support, a full CLI, and zero-idle-RAM `systemd --user` timers.

## Features

- **Hearth Cloud Drives (rclone) first-class integration**: automatically discovers every cloud drive set up in Hearth (`Settings › Internet Accounts › Cloud Drives` / `rclone config`) — Google Drive, Backblaze B2, Cloudflare R2, S3, SFTP, OneDrive, Dropbox, WebDAV, and ~70 more — with an inline remote folder browser and one-click link to Hearth's guided drive wizard.
- **Any restic destination**: local/external disks, NAS mounts, SFTP, S3, Backblaze B2, rest-server, or custom restic URIs.
- **Guided Backup Plans**: native folder chooser, smart exclusion presets (`Caches`, `node_modules`, Rust `target/`, Python `.venv`, `Trash`, VMs), `--exclude-caches` / `--one-file-system`, GFS retention policies, and lifecycle hooks (`before_backup`, `after_backup`, `on_success`, `on_error`).
- **Interactive Snapshot Browser & Selective Restore**: browse files and folders inside any snapshot, tick individual files/folders or restore the entire snapshot, and reveal restored files in Grove / Finder / Explorer.
- **Scheduled Btrfs Snapshots & Restores (Linux)**: auto-detects mounted Btrfs subvolumes, schedules hourly/daily/weekly read-only snapshots via `systemd --user` timers, applies GFS retention, opens snapshots directly in Grove, and restores files instantly using Copy-on-Write (`cp -a --reflink=auto`).
- **Zero-idle-RAM native scheduling**: generates and manages `systemd --user` `.timer` + `.service` units (`cairn-plan-*.timer`, `cairn-btrfs-*.timer`, `cairn-prune-*.timer`, `cairn-check-*.timer`) with `Persistent=true` catch-up and live progress visible in the GUI whenever a scheduled run is active.
- **Restic Console**: run arbitrary restic commands (`snapshots`, `diff`, `check`, `stats`, `key list`, etc.) with repository credentials loaded from Hearth's Secret Service keyring (`oo7`) / macOS Keychain.
- **Global Menus & Hearth Theme**: exports native global menus (`GlobalMenuBar`) to Hearth's top menu bar and macOS's menu bar, plus an in-window macOS-style `AppMenu`, following Hearth's light/dark appearance and accent color.
- **Full CLI**: `cairn status`, `cairn run <plan>`, `cairn snapshots`, `cairn ls`, `cairn restore`, `cairn forget`, `cairn prune`, `cairn check`, `cairn timers sync`, `cairn btrfs snap|list|restore`, `cairn restic <repo> -- ...`.

## Build & Run

```bash
# Run via Nix flake
nix run github:benwbooth/cairn

# Develop locally
nix develop -c cargo build
./target/debug/cairn
```

## Tests & Headless Screenshots

```bash
# Core unit + real end-to-end restic tests
nix develop -c cargo test -p cairn-core

# Headless demo screenshot (no real backups touched)
QT_QPA_PLATFORM=offscreen DBUS_SESSION_BUS_ADDRESS=disabled: \
  CAIRN_DEMO=1 CAIRN_NO_KEYRING=1 CAIRN_NO_NOTIFY=1 CAIRN_NO_SYSTEMCTL=1 \
  ./target/debug/cairn --screenshot /tmp/cairn.png
```

## License

MIT
