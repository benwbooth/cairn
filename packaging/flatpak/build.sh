#!/bin/sh
# Runs inside flatpak-builder (see io.github.benwbooth.Cairn.yml).
set -eu

export QMAKE="$(command -v qmake6 || command -v qmake)"
echo "Qt $("$QMAKE" -query QT_VERSION)"

cargo build --release --locked -p cairn -p cairn-core

install -Dm755 target/release/cairn /app/bin/cairn
install -Dm755 target/release/cairn-cli /app/bin/cairn-cli
install -Dm644 packaging/linux/io.github.benwbooth.Cairn.desktop /app/share/applications/io.github.benwbooth.Cairn.desktop
install -Dm644 packaging/linux/io.github.benwbooth.Cairn.metainfo.xml /app/share/metainfo/io.github.benwbooth.Cairn.metainfo.xml
install -Dm644 icons/cairn.svg /app/share/icons/hicolor/scalable/apps/io.github.benwbooth.Cairn.svg
install -Dm644 packaging/icons/cairn-512.png /app/share/icons/hicolor/512x512/apps/io.github.benwbooth.Cairn.png

# Bundle official restic and rclone static binaries so the Flatpak works out of the box.
arch=$(uname -m)
case "$arch" in
  x86_64)  goarch=amd64 ;;
  aarch64) goarch=arm64 ;;
  *) echo "Unsupported arch: $arch" >&2; exit 1 ;;
esac

RESTIC_VER=0.18.0
curl -fsSL "https://github.com/restic/restic/releases/download/v${RESTIC_VER}/restic_${RESTIC_VER}_linux_${goarch}.bz2" \
  | bunzip2 > restic-bin
install -Dm755 restic-bin /app/bin/restic

RCLONE_VER=1.69.1
curl -fsSL -o rclone.zip "https://downloads.rclone.org/v${RCLONE_VER}/rclone-v${RCLONE_VER}-linux-${goarch}.zip"
python3 -c '
import zipfile, sys
with zipfile.ZipFile("rclone.zip") as z:
    member = next(n for n in z.namelist() if n.endswith("/rclone"))
    open("rclone-bin", "wb").write(z.read(member))
'
install -Dm755 rclone-bin /app/bin/rclone
