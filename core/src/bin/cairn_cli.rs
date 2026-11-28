//! Standalone, zero-Qt-dependency `cairn-cli` binary.
//!
//! Shares the exact same command surface as `cairn <subcommand>` with zero
//! GUI/Qt runtime dependencies — suitable for static Linux musl builds (works
//! directly on NixOS and headless servers), macOS Terminal/LaunchAgents, and
//! Windows PowerShell/Task Scheduler.

use cairn_core::cli;

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    match args.first().map(|s| s.as_str()) {
        None | Some("--help") | Some("-h") | Some("help") => {
            print!("{}", cli::USAGE);
        }
        Some("--version") | Some("-V") | Some("version") => {
            println!("cairn-cli {}", env!("CARGO_PKG_VERSION"));
        }
        Some(cmd) if cli::COMMANDS.contains(&cmd) => {
            if let Err(e) = cli::run(cmd, args[1..].to_vec()) {
                eprintln!("cairn: {e:#}");
                cairn_core::mount_browse::unmount_all();
                std::process::exit(1);
            }
            cairn_core::mount_browse::unmount_all();
        }
        Some(other) => {
            eprintln!("cairn: unknown command '{other}'\n\n{}", cli::USAGE);
            std::process::exit(2);
        }
    }
}
