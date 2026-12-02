pragma Singleton
import QtQuick

// Every action with its shortcut (for menus, tooltips, and the Help window)
// and searchable Cairn documentation topics.
QtObject {
    readonly property var shortcuts: [
        { id: "overview", group: "Go", action: "Overview dashboard", keys: ["Ctrl+1"] },
        { id: "activity", group: "Go", action: "Activity & operation history", keys: ["Ctrl+2"] },
        { id: "schedules", group: "Go", action: "Scheduled systemd timers", keys: ["Ctrl+3"] },

        { id: "newrepo", group: "Backups", action: "Add a repository…", keys: ["Ctrl+Shift+R"] },
        { id: "newplan", group: "Backups", action: "Add a backup plan…", keys: ["Ctrl+N"] },
        { id: "backupnow", group: "Backups", action: "Run selected plan now", keys: ["Ctrl+B"] },
        { id: "refresh", group: "Backups", action: "Refresh status & snapshots", keys: ["F5", "Ctrl+R"] },
        { id: "synctimers", group: "Backups", action: "Sync systemd --user timers", keys: ["Ctrl+Shift+T"] },

        { id: "settings", group: "Cairn", action: "Settings", keys: ["Ctrl+,"] },
        { id: "sidebar", group: "Cairn", action: "Show or hide sidebar", keys: ["Ctrl+Alt+S"] },
        { id: "quit", group: "Cairn", action: "Quit Cairn", keys: ["Ctrl+Q"] },

        { id: "help", group: "Help", action: "Cairn Help", keys: ["F1"] },
        { id: "shortcutlist", group: "Help", action: "Keyboard shortcuts", keys: ["Ctrl+/"] }
    ]

    function entry(id) {
        for (const s of shortcuts) if (s.id === id) return s
        return null
    }
    function key(id) {
        const e = entry(id)
        return e && e.keys.length ? e.keys[0] : ""
    }
    function tip(text, id) {
        const k = key(id)
        return k ? text + "  (" + k + ")" : text
    }

    readonly property var topics: [
        {
            title: "What Cairn does",
            body: "Cairn is a native backup manager built on restic, Hearth's rclone Cloud Drives, and systemd user timers.\n• Repositories store encrypted, deduplicated snapshots locally, on SFTP/S3/B2/REST servers, or on any cloud drive configured in Hearth.\n• Backup Plans define which folders to back up, what to exclude, how often systemd should run them, and how many snapshots to retain.\n• Scheduled backups run directly through systemd --user timers — zero idle memory when the window is closed, and live progress appears automatically if you open Cairn while a backup is running."
        },
        {
            title: "Using Hearth Cloud Drives (rclone)",
            body: "Every cloud drive you set up in Hearth (Settings › Internet Accounts › Cloud Drives) is stored in rclone's shared config and shows up automatically when you add a Repository in Cairn.\n1. Click Add Repository and keep Hearth Cloud Drive selected.\n2. Pick a configured cloud drive (Google Drive, Backblaze B2, Cloudflare R2, S3, SFTP, OneDrive, Dropbox, WebDAV, and ~70 more) or click Add Cloud Drive in Hearth Settings… to walk through Hearth's guided wizard.\n3. Pick or type a destination folder (for example Backups/cairn) and set a strong repository password.\n4. Click Test Connection and Save & Initialize."
        },
        {
            title: "Repository passwords & recovery",
            body: "Restic encrypts every chunk of your backups before leaving this computer. By default Cairn stores your repository password in Hearth's Secret Service keyring (oo7) so scheduled systemd backups can unlock it automatically while logged in.\nIMPORTANT: Always keep a copy of each repository password in your password manager (such as Latch) or printed safely offline. Without the password, encrypted backups cannot be restored."
        },
        {
            title: "Scheduled backups with systemd timers",
            body: "Whenever you save a backup plan or repository maintenance schedule, Cairn writes standard unit files into ~/.config/systemd/user/ and enables them with systemctl --user:\n• cairn-plan-<id>.timer & .service — runs `cairn run --scheduled <id>` at idle I/O and low CPU priority.\n• cairn-prune-<repo>.timer & .service — reclaims unused space on your schedule.\n• cairn-check-<repo>.timer & .service — verifies repository integrity.\nWith Persistent catch-up enabled, if your computer was asleep or powered off during a scheduled window, systemd runs the missed backup shortly after you wake or log in."
        },
        {
            title: "Repository maintenance: prune, check and locks",
            body: "Edit a repository to schedule its maintenance:\n• Scheduled Prune removes data no snapshot needs any more (after a plan's retention has forgotten old snapshots). The percentage is how much unused space to allow before repacking: higher saves cloud traffic, lower saves space.\n• Scheduled Check verifies the repository; the percentage is how much of the backed-up data each check downloads and reads (a different part each time).\n• Remove stale locks clears locks left by a crashed run before each operation. Turn it off if another computer backs up to the same repository at the same time.\n• Extra restic flags apply to every command for that repository.\nA repository's password can come from the keyring or from a file (Password: File), for example one shared with another tool."
        },
        {
            title: "Browsing snapshots & restoring files",
            body: "Open any Repository or Plan and click Browse & Restore on any snapshot. You can navigate folders inside the snapshot, tick specific files or folders (or leave everything unticked to restore the whole snapshot), choose a destination folder, and restore without touching your current files."
        },
        {
            title: "Command line usage",
            body: "Cairn is a full CLI as well as a Qt app:\n  cairn status                  Overview of repos, plans, and timers\n  cairn run <plan-id>           Run a backup plan now\n  cairn snapshots <repo-id>     List snapshots\n  cairn ls <repo> <snap> [dir]  List files inside a snapshot\n  cairn restore <r> <s> --target DIR   Restore files\n  cairn timers sync             Regenerate and enable systemd --user timers\n  cairn restic <repo> -- <args> Run any raw restic command with credentials\n  cairn --help                  Full command reference"
        }
    ]
}
