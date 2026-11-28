{
  description = "cairn: Restic, Hearth rclone, and Btrfs backup manager with Qt Quick UI, CLI, and systemd timers";

  # Same nixpkgs revision as grove, canopy, and latch so Cairn uses the exact
  # Qt build that Hearth's style and platform plugins target.
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/ab5c18fdedfc8f9bbc9d773f10a540790e2787a7";

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAll = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
      qtFor = pkgs: with pkgs.qt6; [ qtbase qtdeclarative qtsvg qtwayland qtimageformats ];
      qtEnvFor = pkgs: pkgs.qt6.env "qt-cairn-${pkgs.qt6.qtbase.version}" ((builtins.tail (qtFor pkgs)) ++ [ pkgs.libGL ]);
      linkedFor = pkgs: [ ];
    in
    {
      packages = forAll (pkgs:
        let
          qtEnv = qtEnvFor pkgs;
          cargoDeps = pkgs.rustPlatform.importCargoLock { lockFile = ./Cargo.lock; };
          src = pkgs.lib.cleanSourceWith {
            src = ./.;
            filter = path: type: !(pkgs.lib.hasInfix "/target" path) && baseNameOf path != ".qt-env" && baseNameOf path != "result";
          };
          persistentCargo = name: cargoArgs: ''
            runHook preBuild
            workDir=$TMPDIR/cargo-nix
            if [ -w /var/tmp/cargo-nix ]; then
              workDir=/var/tmp/cargo-nix/${name}
            fi
            sed -i "s|^directory = .*|directory = \"${cargoDeps}\"|" "$NIX_BUILD_TOP/.cargo/config.toml"
            (
              umask 000
              mkdir -p "$workDir/src" "$workDir/target"
              touch "$workDir"
              rsync -rc --no-times --no-perms --chmod=a+rwX --delete ./ "$workDir/src/"
              export NIX_ENFORCE_PURITY=0
              cd "$workDir/src"
              rm -rf "$workDir/target/cxxqt"
              CARGO_HOME="$NIX_BUILD_TOP/.cargo" CARGO_TARGET_DIR="$workDir/target" \
                cargo build ${cargoArgs} --offline --locked -j "$NIX_BUILD_CORES"
              find "$workDir/target" -mindepth 1 -user "$(id -u)" ! -perm -o+w -exec chmod a+rwX {} + 2>/dev/null || true
            )
            ln -sfn "$workDir/target" target
            runHook postBuild
          '';
          whitesurIcons = pkgs.runCommand "cairn-whitesur-icons" { } ''
            mkdir -p $out/share/icons
            for t in WhiteSur WhiteSur-dark WhiteSur-light; do
              ln -s ${pkgs.whitesur-icon-theme}/share/icons/$t $out/share/icons/$t
            done
          '';
          cairn = pkgs.rustPlatform.buildRustPackage {
            pname = "cairn";
            version = (pkgs.lib.importTOML ./Cargo.toml).package.version;
            inherit src cargoDeps;
            nativeBuildInputs = [ pkgs.pkg-config pkgs.qt6.wrapQtAppsHook pkgs.qt6.qtbase pkgs.rsync pkgs.makeWrapper ];
            buildInputs = qtFor pkgs ++ [ qtEnv pkgs.libGL ] ++ linkedFor pkgs;
            env.QMAKE = "${qtEnv}/bin/qmake";
            preBuild = ''
              export QMAKE=${qtEnv}/bin/qmake
            '';
            buildPhase = persistentCargo "cairn" "--release -p cairn -p cairn-core";
            installPhase = ''
              runHook preInstall
              install -Dm755 target/release/cairn $out/bin/cairn
              install -Dm755 target/release/cairn-cli $out/bin/cairn-cli
              install -Dm644 icons/cairn.svg $out/share/icons/hicolor/scalable/apps/cairn.svg
              ${pkgs.gtk3}/bin/gtk-update-icon-cache -f -t $out/share/icons/hicolor
              install -Dm644 data/cairn.desktop $out/share/applications/cairn.desktop
              runHook postInstall
            '';
            doCheck = false;
            dontWrapQtApps = true;
            postFixup = ''
              wrapQtApp $out/bin/cairn \
                --suffix PATH : ${pkgs.lib.makeBinPath [ pkgs.restic pkgs.rclone pkgs.btrfs-progs ]} \
                --set-default CAIRN_FONT_DIR ${pkgs.inter}/share/fonts/truetype \
                --suffix XDG_DATA_DIRS : ${whitesurIcons}/share
              wrapProgram $out/bin/cairn-cli \
                --suffix PATH : ${pkgs.lib.makeBinPath [ pkgs.restic pkgs.rclone pkgs.btrfs-progs ]}
            '';
            meta = {
              description = "Restic, Hearth rclone, and Btrfs backup manager (Rust + Qt Quick)";
              homepage = "https://github.com/benwbooth/cairn";
              license = pkgs.lib.licenses.mit;
              mainProgram = "cairn";
              platforms = pkgs.lib.platforms.linux;
            };
          };
        in
        { default = cairn; inherit cairn; });

      apps = forAll (pkgs: {
        default = { type = "app"; program = "${self.packages.${pkgs.system}.default}/bin/cairn"; };
      });

      devShells = forAll (pkgs:
        let qtEnv = qtEnvFor pkgs; in
        {
          default = pkgs.mkShell {
            packages = [
              pkgs.cargo
              pkgs.rustc
              pkgs.clippy
              pkgs.rustfmt
              pkgs.pkg-config
              qtEnv
              pkgs.libGL
              pkgs.git
              pkgs.restic
              pkgs.rclone
              pkgs.btrfs-progs
              pkgs.sqlite
              pkgs.xvfb-run
            ];
            buildInputs = linkedFor pkgs;
            QMAKE = "${qtEnv}/bin/qmake";
            "CARGO_TARGET_${pkgs.stdenv.hostPlatform.rust.cargoEnvVarTarget}_LINKER" = "cc";
            shellHook = ''
              if [ -f Cargo.toml ] && grep -q '^name = "cairn"' Cargo.toml; then
                ln -sfn ${qtEnv} .qt-env
              fi
              export NIX_LDFLAGS="''${NIX_LDFLAGS//"-rpath $out/lib"/}"
              export CAIRN_FONT_DIR=''${CAIRN_FONT_DIR:-${pkgs.inter}/share/fonts/truetype}
              export XDG_DATA_DIRS="${pkgs.whitesur-icon-theme}/share:''${XDG_DATA_DIRS:-}"
            '';
          };
        });
    };
}
