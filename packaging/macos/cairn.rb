# Homebrew cask template; the Release workflow fills it in and pushes it to
# the homebrew-tap repository as Casks/cairn.rb.
cask "cairn" do
  arch arm: "arm64", intel: "x86_64"

  version "@VERSION@"
  sha256 arm:   "@SHA_ARM@",
         intel: "@SHA_INTEL@"

  url "https://github.com/@REPO@/releases/download/@TAG@/Cairn-#{version}-macos-#{arch}.dmg"
  name "Cairn"
  desc "Encrypted restic, rclone, and Btrfs backup & snapshot manager"
  homepage "https://github.com/@REPO@"

  depends_on macos: ">= :ventura"

  app "Cairn.app"
  binary "#{appdir}/Cairn.app/Contents/MacOS/cairn"
  binary "#{appdir}/Cairn.app/Contents/MacOS/cairn-cli"

  # The app is signed ad hoc, not notarized: let macOS open it.
  postflight do
    system_command "/usr/bin/xattr",
                   args: ["-dr", "com.apple.quarantine", "#{appdir}/Cairn.app"]
  end

  zap trash: [
    "~/Library/Application Support/cairn",
    "~/.config/cairn",
    "~/.local/state/cairn",
  ]
end
