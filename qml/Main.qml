import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window
import Qt.labs.platform as Platform
import GlobalMenu
import Cairn

// Cairn main window: Hearth / macOS 26 frameless chrome, GlobalMenuBar (Hearth
// & macOS top menu bar) + in-window AppMenu, Finder-style sidebar, Backrest-style
// plan/repo/snapshot/activity/schedule/Btrfs views, and guided setup sheets.
ApplicationWindow {
    id: win
    flags: Qt.Window | Qt.FramelessWindowHint
    visible: cairn.env("CAIRN_START_HIDDEN") === ""
    width: 1120
    height: 740
    minimumWidth: 780
    minimumHeight: 520
    title: "Cairn"
    color: Theme.window

    Cairn {
        id: cairn
        onActivateRequested: json => {
            let r = {}
            try { r = JSON.parse(json) || {} } catch (e) {}
            if (r.background === "1" || r.background === true) return
            win.showWindow(r.page || "", r.id || "")
        }
    }

    readonly property var cn: cairn
    readonly property alias toast: toast

    // ---- Reactive state parsed from cairn-core JSON ----
    readonly property var status: { try { return JSON.parse(cairn.statusJson || "{}") } catch (e) { return {} } }
    readonly property var liveOps: { try { return JSON.parse(cairn.liveJson || "[]") } catch (e) { return [] } }
    readonly property var repos: status.repos || []
    readonly property var plans: status.plans || []
    readonly property var btrfsPlans: status.btrfs_plans || []
    readonly property var operations: status.operations || []
    readonly property var timers: status.timers || []
    readonly property var appSettings: (status.config && status.config.settings) ? status.config.settings : {}
    readonly property bool btrfsVisible: ((status.btrfs || {}).available === true) || btrfsPlans.length > 0
    readonly property int activeTimerCount: timers.filter(t => t.enabled).length
    readonly property int recentErrorCount: operations.slice(0, 20).filter(o => o.status === "error").length
    readonly property real totalStoredBytes: repos.reduce((acc, r) => acc + ((r.stats && r.stats.total_size) ? r.stats.total_size : 0), 0)
    readonly property int totalSnapshots: repos.reduce((acc, r) => acc + (r.snapshots_count || 0), 0)

    property string page: "overview"    // overview | activity | schedules | plan | repo | btrfs
    property string selectedId: ""
    property bool _sidebarReady: false
    property bool sidebarShown: cairn.initialSidebarShown !== false
    property int sidebarWidth: {
        const defW = Math.round(230 * Theme.pt)
        const minW = Math.round(170 * Theme.pt)
        const maxW = Math.round(420 * Theme.pt)
        const saved = cairn.initialSidebarWidth || 0
        return saved > 0 ? Math.max(minW, Math.min(maxW, saved)) : defW
    }
    property real sidebarReveal: win.sidebarShown ? 1.0 : 0.0
    Behavior on sidebarReveal {
        enabled: win._sidebarReady && !Theme.reduceMotion
        NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
    }
    function persistSidebarState() {
        if (cairn.saveSidebarState) cairn.saveSidebarState(win.sidebarShown, Math.round(win.sidebarWidth))
    }
    function toggleSidebar() {
        win.sidebarShown = !win.sidebarShown
        win.persistSidebarState()
    }
    onWidthChanged: {
        if (win.width <= 0) return
        const minW = Math.round(170 * Theme.pt)
        const maxW = Math.max(minW, Math.min(Math.round(420 * Theme.pt), Math.round(win.width * 0.45)))
        if (win.sidebarWidth > maxW) win.sidebarWidth = maxW
    }
    readonly property bool anySheet: repoSheet.visible || planSheet.visible || btrfsSheet.visible || browserSheet.visible || consoleSheet.visible || opLogSheet.visible || settingsSheet.visible || helpWindow.visible || confirm.visible

    Binding { target: Theme; property: "mode"; value: win.appSettings.appearance || "auto" }

    Component.onCompleted: {
        try { Theme.hearth = JSON.parse(cairn.env("CAIRN_HEARTH") || "{}") || {} } catch (e) {}
        Theme.wheelDebug = cairn.env("CAIRN_WHEEL_DEBUG") !== ""
        const initPage = cairn.env("CAIRN_OPEN_PAGE")
        if (initPage !== "") win.go(initPage, cairn.env("CAIRN_OPEN_ID") || "")
        cairn.setIconTheme(Theme.dark)
        cairn.start()
        win._sidebarReady = true
        if (testing) testTimer.start()
    }
    Connections { target: Theme; function onDarkChanged() { cairn.setIconTheme(Theme.dark) } }

    // ---- System tray icon ----
    property bool quitting: false
    function quitApp() { quitting = true; Qt.quit() }
    function showWindow(p, id) {
        if (p && p !== "") win.go(p, id !== undefined ? id : "")
        win.visible = true
        win.showNormal()
        win.raise()
        win.requestActivate()
    }
    onClosing: close => {
        if (tray.available && !win.testing && !win.quitting) {
            close.accepted = false
            win.hide()
        }
    }
    Platform.SystemTrayIcon {
        id: tray
        visible: !win.testing
        icon.source: cairn.env("CAIRN_ICONS") ? "file://" + cairn.env("CAIRN_ICONS") + ((win.liveOps.length > 0 || win.recentErrorCount > 0) ? "/cairn-tray-active-symbolic.svg" : "/cairn-tray-symbolic.svg") : ""
        tooltip: win.liveOps.length > 0 ? "Cairn: backup running…"
            : win.recentErrorCount > 0 ? "Cairn: " + win.recentErrorCount + " recent error(s)"
            : "Cairn: " + win.totalSnapshots + " snapshots · " + win.activeTimerCount + " active schedules"
        onActivated: reason => {
            if (reason === Platform.SystemTrayIcon.Trigger) {
                if (win.visible && win.active) win.hide()
                else win.showWindow("")
            }
        }
        menu: Platform.Menu {
            Platform.MenuItem { text: "Open Cairn"; onTriggered: win.showWindow("") }
            Platform.MenuItem { text: "Overview"; onTriggered: win.showWindow("overview") }
            Platform.MenuItem { text: "Activity"; onTriggered: win.showWindow("activity") }
            Platform.MenuItem { text: "Schedules"; onTriggered: win.showWindow("schedules") }
            Platform.MenuSeparator {}
            Platform.MenuItem { text: "Quit Cairn"; onTriggered: win.quitApp() }
        }
    }

    // ---- Helper lookups ----
    function repoEntry(id) { return repos.find(r => r.repo.id === id) || null }
    function planEntry(id) { return plans.find(p => p.plan.id === id) || null }
    function btrfsEntry(id) { return btrfsPlans.find(b => b.plan.id === id) || null }
    function repoName(id) { const r = repoEntry(id); return r ? r.repo.name : id }
    function planName(id) { const p = planEntry(id); if (p) return p.plan.name; const b = btrfsEntry(id); return b ? b.plan.name : id }
    function liveForPlan(id) { return liveOps.find(o => o.plan_id === id) || null }

    function go(p, id) {
        page = p
        if (id !== undefined) selectedId = id
    }

    // ---- Async RPC helper ----
    function api(cmd, args, done, failed) {
        Async.call(cairn, k => cairn.call(k, cmd, JSON.stringify(args || {})), r => {
            if (r && r.ok) { if (done) done(r.result) }
            else if (failed) failed(r ? r.error : "Cairn error")
            else toast.show(r ? r.error : "Cairn error", [], true)
        })
    }

    // ---- Actions ----
    function openNewRepo() { repoSheet.openNew() }
    function openEditRepo(r) { repoSheet.openEdit(r) }
    function openNewPlan(repoId) { planSheet.openNew(repoId || "") }
    function openEditPlan(p) { planSheet.openEdit(p) }
    function openNewBtrfs() { btrfsSheet.openNew() }
    function openEditBtrfs(bp) { btrfsSheet.openEdit(bp) }
    function openSnapshotBrowser(repoId, snap) { browserSheet.openRestic(repoId, snap) }
    function openBtrfsBrowser(bp, snap) { browserSheet.openBtrfs(bp, snap) }
    function openConsole(repo) { consoleSheet.openFor(repo) }
    function openOpLog(op) { opLogSheet.openFor(op) }
    function confirmSheet(title, message, okText, run) { confirm.ask(title, message, okText, run) }

    function runPlanNow(id, dryRun) {
        toast.show((dryRun ? "Dry-running " : "Starting backup: ") + planName(id) + "…")
        api("run_plan", { id: id, dry_run: !!dryRun }, r => {
            toast.show("Backup complete: " + planName(id) + (r.bytes_added ? " (+" + Theme.fmtBytes(r.bytes_added) + ")" : ""))
        })
    }
    function cancelOp(opId) {
        api("cancel_op", { op_id: opId }, () => toast.show("Stopping operation #" + opId + "…"))
    }
    function deleteOperation(opId) {
        api("delete_operation", { op_id: opId }, () => toast.show("Removed activity entry"))
    }
    function clearErrors() {
        api("clear_errors", {}, r => toast.show("Cleared " + (r.removed || 0) + " error" + ((r.removed || 0) === 1 ? "" : "s")))
    }
    function clearHistory() {
        api("clear_operations", {}, r => toast.show("Cleared " + (r.removed || 0) + " history entr" + ((r.removed || 0) === 1 ? "y" : "ies")))
    }
    function deleteRepo(id) {
        api("delete_repo", { id: id }, () => { toast.show("Repository removed"); if (page === "repo" && selectedId === id) go("overview") })
    }
    function deletePlan(id) {
        api("delete_plan", { id: id }, () => { toast.show("Backup plan deleted"); if (page === "plan" && selectedId === id) go("overview") })
    }
    function forgetPlanNow(id) {
        toast.show("Applying retention policy…")
        api("forget_plan", { plan_id: id }, () => toast.show("Retention applied"))
    }
    function forgetSnapshot(repoId, snapId, prune) {
        api("forget_snapshot", { repo_id: repoId, snapshot_id: snapId, prune: !!prune }, () => toast.show("Snapshot forgotten"))
    }
    function refreshRepoSnapshots(repoId) {
        toast.show("Refreshing snapshots…")
        api("refresh_snapshots", { repo_id: repoId }, s => toast.show("Loaded " + (s ? s.length : 0) + " snapshots"))
    }
    function refreshRepoAll(repoId) {
        toast.show("Refreshing repository…")
        api("refresh_snapshots", { repo_id: repoId }, () => {
            api("stats_repo", { repo_id: repoId }, () => toast.show("Repository refreshed"))
        })
    }
    function repoOp(cmd, args, okMsg) {
        toast.show("Working…")
        api(cmd, args, () => toast.show(okMsg))
    }
    function syncTimers() {
        api("sync_timers", {}, r => {
            const n = (r.enabled || []).length
            const w = (r.warnings || []).length
            toast.show("Synced " + n + " scheduled timer" + (n === 1 ? "" : "s") + (w ? " (" + w + " warning)" : ""))
        })
    }
    function btrfsSnapNow(id) {
        toast.show("Taking Btrfs snapshot…")
        api("btrfs_snap", { id: id }, s => toast.show("Snapshot created: " + s.name))
    }
    function btrfsRetentionNow(id) {
        api("btrfs_retention", { id: id }, r => toast.show("Retention removed " + (r.removed || 0) + " older snapshot(s)"))
    }
    function btrfsDeleteSnapshot(planId, snapName) {
        api("btrfs_delete_snapshot", { plan_id: planId, snapshot: snapName }, () => toast.show("Deleted snapshot " + snapName))
    }
    function deleteBtrfsPlan(id) {
        api("delete_btrfs_plan", { id: id }, () => { toast.show("Btrfs plan deleted"); if (page === "btrfs" && selectedId === id) go("overview") })
    }

    // ---- Global Menu Bar (Hearth desktop shell & macOS) + In-window AppMenu ----
    readonly property var menuModel: [
        {
            title: "Cairn",
            items: [
                { id: "about", text: "About Cairn", icon: "help-about" },
                { separator: true },
                { id: "settings", text: "Settings…", shortcut: Help.key("settings"), icon: "configure|preferences-system" },
                { separator: true },
                { id: "quit", text: "Quit Cairn", shortcut: Help.key("quit"), icon: "application-exit" }
            ]
        },
        {
            title: "File",
            items: [
                { id: "newrepo", text: "Add Repository…", shortcut: Help.key("newrepo"), icon: "list-add" },
                { id: "newplan", text: "New Backup Plan…", shortcut: Help.key("newplan"), enabled: win.repos.length > 0, icon: "document-new" },
                { id: "newbtrfs", text: "New Btrfs Snapshot Plan…", enabled: win.btrfsVisible, icon: "drive-harddisk" },
                { separator: true },
                { id: "hearthdrives", text: "Cloud Drives in Hearth Settings…", enabled: (win.status.rclone || {}).hearth_available === true, icon: "folder-cloud" }
            ]
        },
        {
            title: "Backups",
            items: [
                { id: "backupnow", text: "Back Up Selected Plan Now", shortcut: Help.key("backupnow"), enabled: win.page === "plan" && win.selectedId !== "", icon: "media-playback-start" },
                { id: "btrfssnap", text: "Take Btrfs Snapshot Now", enabled: win.page === "btrfs" && win.selectedId !== "", icon: "camera-photo" },
                { separator: true },
                { id: "refresh", text: "Refresh Status", shortcut: Help.key("refresh"), icon: "view-refresh" },
                { id: "synctimers", text: "Sync Scheduled Timers", shortcut: Help.key("synctimers"), icon: "clock|appointment-soon" }
            ]
        },
        {
            title: "View",
            items: [
                { id: "overview", text: "Overview", shortcut: Help.key("overview"), checkable: true, checked: win.page === "overview", icon: "go-home" },
                { id: "activity", text: "Activity", shortcut: Help.key("activity"), checkable: true, checked: win.page === "activity", icon: "view-history" },
                { id: "schedules", text: "Schedules", shortcut: Help.key("schedules"), checkable: true, checked: win.page === "schedules", icon: "clock" },
                { separator: true },
                { id: "sidebar", text: "Show Sidebar", shortcut: Help.key("sidebar"), checkable: true, checked: win.sidebarShown, icon: "sidebar-show-symbolic" }
            ]
        },
        {
            title: "Help",
            items: [
                { id: "help", text: "Cairn Help", shortcut: Help.key("help"), icon: "help-about" },
                { id: "shortcuts", text: "Keyboard Shortcuts", shortcut: Help.key("shortcutlist"), icon: "preferences-desktop-keyboard" }
            ]
        }
    ]

    function menuAction(id) {
        switch (id) {
        case "about": toast.show("Cairn — Restic, Hearth rclone, and Btrfs backup manager"); break
        case "settings": settingsSheet.openSettings(); break
        case "quit": win.quitApp(); break
        case "newrepo": openNewRepo(); break
        case "newplan": openNewPlan(); break
        case "newbtrfs": openNewBtrfs(); break
        case "hearthdrives": api("open_hearth_cloud_drives", { arg: "clouddrives:add" }); break
        case "backupnow": if (page === "plan" && selectedId) runPlanNow(selectedId, false); break
        case "btrfssnap": if (page === "btrfs" && selectedId) btrfsSnapNow(selectedId); break
        case "refresh": cairn.refresh(); toast.show("Status refreshed"); break
        case "synctimers": syncTimers(); break
        case "overview": go("overview"); break
        case "activity": go("activity"); break
        case "schedules": go("schedules"); break
        case "sidebar": toggleSidebar(); break
        case "help": helpWindow.openAt(0); break
        case "shortcuts": helpWindow.openAt(1); break
        }
    }

    // Export menus to Hearth's top menu bar (and macOS native menu bar!)
    GlobalMenuBar {
        id: globalMenu
        window: win
        model: win.menuModel
        onTriggered: id => win.menuAction(id)
    }

    // In-window macOS-style AppMenu (opened from toolbar ☰ button)
    AppMenu {
        id: appMenu
        model: win.menuModel
        appMenuAtEnd: true
        dark: Theme.dark
        accent: Theme.accent
        iconUrl: name => Theme.iconUrl(name, Theme.fg)
        onTriggered: id => win.menuAction(id)
    }

    // ---- Keyboard shortcuts ----
    Shortcut { sequence: "Ctrl+1"; enabled: !win.anySheet; onActivated: win.go("overview") }
    Shortcut { sequence: "Ctrl+2"; enabled: !win.anySheet; onActivated: win.go("activity") }
    Shortcut { sequence: "Ctrl+3"; enabled: !win.anySheet; onActivated: win.go("schedules") }
    Shortcut { sequence: "Ctrl+Shift+R"; enabled: !win.anySheet; onActivated: win.openNewRepo() }
    Shortcut { sequence: "Ctrl+N"; enabled: !win.anySheet && win.repos.length > 0; onActivated: win.openNewPlan() }
    Shortcut { sequence: "Ctrl+B"; enabled: !win.anySheet && win.page === "plan" && win.selectedId !== ""; onActivated: win.runPlanNow(win.selectedId, false) }
    Shortcut { sequence: "F5"; enabled: !win.anySheet; onActivated: win.menuAction("refresh") }
    Shortcut { sequence: "Ctrl+R"; enabled: !win.anySheet; onActivated: win.menuAction("refresh") }
    Shortcut { sequence: "Ctrl+Shift+T"; enabled: !win.anySheet; onActivated: win.syncTimers() }
    Shortcut { sequence: "Ctrl+,"; enabled: !win.anySheet; onActivated: settingsSheet.openSettings() }
    Shortcut { sequence: "Ctrl+Alt+S"; enabled: !win.anySheet; onActivated: win.toggleSidebar() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: win.quitApp() }
    Shortcut { sequence: "F1"; onActivated: helpWindow.openAt(0) }
    Shortcut { sequence: "Ctrl+/"; onActivated: helpWindow.openAt(1) }

    // ---- Window shell (with 0.001 px nudge so native text never lands on half-pixel) ----
    Item {
        id: root
        anchors.fill: parent
        transform: Translate { x: 0.001; y: 0.001 }

        // Main split: animated Sidebar | Content + Toolbar
        Item {
            id: splitArea
            anchors.fill: parent

            // Left sidebar column (animated reveal width + fixed-width sliding inner panel)
            Item {
                id: sidebarClip
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: Math.round(win.sidebarWidth * win.sidebarReveal)
                visible: win.sidebarReveal > 0.005
                clip: true

                Rectangle {
                    id: sidebarPanel
                    width: win.sidebarWidth
                    height: parent.height
                    x: parent.width - width
                    color: Theme.sidebar

                    // Top-left sidebar header (draggable window area + brand)
                    Item {
                        id: sideTop
                        width: parent.width
                        height: Theme.toolbarHeight
                        ChromeTitleArea { anchors.fill: parent; window: win; menuDark: Theme.dark; menuAccent: Theme.accent }
                        Row {
                            anchors.left: parent.left; anchors.leftMargin: 14
                            anchors.right: parent.right; anchors.rightMargin: 14
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 8
                            GIcon { name: "cairn|drive-harddisk"; size: 20; anchors.verticalCenter: parent.verticalCenter }
                            GLabel { text: "Cairn"; font.pixelSize: Theme.title; font.weight: Font.DemiBold; anchors.verticalCenter: parent.verticalCenter }
                        }
                    }
                    Sidebar {
                        anchors.top: sideTop.bottom; anchors.bottom: parent.bottom
                        anchors.left: parent.left; anchors.right: parent.right
                        win: win
                    }
                }
            }

            // Right main pane (toolbar + active page)
            Item {
                id: mainPane
                x: sidebarClip.width
                width: parent.width - x
                height: parent.height

                // Toolbar / Title bar
                Rectangle {
                    id: toolbar
                    anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
                    height: Theme.toolbarHeight
                    color: Theme.toolbar

                    ChromeTitleArea { anchors.fill: parent; window: win; menuDark: Theme.dark; menuAccent: Theme.accent }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10; anchors.rightMargin: 6
                        spacing: 8

                        GButton {
                            id: sidebarToggleBtn
                            iconName: "sidebar-show-symbolic"
                            checked: win.sidebarShown
                            tip: Help.tip(win.sidebarShown ? "Hide sidebar" : "Show sidebar", "sidebar")
                            onClicked: win.toggleSidebar()
                        }
                        GLabel {
                            font.weight: Font.DemiBold
                            font.pixelSize: Theme.title
                            text: {
                                if (win.page === "overview") return "Overview"
                                if (win.page === "activity") return "Activity"
                                if (win.page === "schedules") return "Schedules"
                                if (win.page === "plan") return win.planName(win.selectedId)
                                if (win.page === "repo") return win.repoName(win.selectedId)
                                if (win.page === "btrfs") return win.planName(win.selectedId)
                                return "Cairn"
                            }
                        }

                        // Live running pill in toolbar
                        Rectangle {
                            visible: win.liveOps.length > 0
                            height: 24; width: livePillRow.implicitWidth + 16; radius: 12
                            color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.16)
                            Row {
                                id: livePillRow; anchors.centerIn: parent; spacing: 6
                                BusyDots { running: true; anchors.verticalCenter: parent.verticalCenter }
                                GLabel {
                                    font.pixelSize: Theme.small; font.weight: Font.DemiBold; color: Theme.accent
                                    text: win.liveOps.length + " running"
                                }
                            }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: win.go("overview") }
                        }

                        Item { Layout.fillWidth: true }

                        GButton {
                            iconName: "view-refresh"
                            tip: Help.tip("Refresh status & timers", "refresh")
                            onClicked: win.menuAction("refresh")
                        }
                        GButton {
                            iconName: "configure|preferences-system"
                            tip: Help.tip("Settings", "settings")
                            onClicked: settingsSheet.openSettings()
                        }
                        MacMenuButton {
                            id: menuBtn
                            menu: appMenu
                            dark: Theme.dark
                            fg: Theme.fg
                            tip: "Menu"
                        }
                        ChromeButtons {
                            window: win
                            fg: Theme.fg
                            bg: Theme.toolbar
                        }
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right
                        height: 1; color: Theme.separator
                    }
                }

                // Active view container
                Item {
                    anchors.top: toolbar.bottom; anchors.bottom: parent.bottom
                    anchors.left: parent.left; anchors.right: parent.right

                    OverviewView { anchors.fill: parent; visible: win.page === "overview"; win: win }
                    ActivityView { anchors.fill: parent; visible: win.page === "activity"; win: win }
                    SchedulesView { anchors.fill: parent; visible: win.page === "schedules"; win: win }
                    PlanView { anchors.fill: parent; visible: win.page === "plan"; win: win }
                    RepoView { anchors.fill: parent; visible: win.page === "repo"; win: win }
                    BtrfsView { anchors.fill: parent; visible: win.page === "btrfs"; win: win }
                }
            }

            // Crisp 1px sidebar divider (widens/brightens on hover or active drag)
            Rectangle {
                id: sidebarDivider
                visible: win.sidebarReveal > 0.005
                x: Math.max(0, sidebarClip.width - 1)
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: (sidebarResizeHandle.dragging || sidebarResizeHandle.containsMouse) ? 2 : 1
                color: sidebarResizeHandle.dragging ? Theme.accent
                     : sidebarResizeHandle.containsMouse ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.55)
                     : Theme.separator
                z: 999
                Behavior on color { enabled: !Theme.reduceMotion; ColorAnimation { duration: 100 } }
            }

            // Drag-to-resize handle along the right edge of the sidebar (double-click resets)
            MouseArea {
                id: sidebarResizeHandle
                visible: win.sidebarShown && win.sidebarReveal > 0.95
                x: sidebarClip.width - 4
                anchors.top: parent.top; anchors.topMargin: 6
                anchors.bottom: parent.bottom; anchors.bottomMargin: 6
                width: 9
                z: 1000
                hoverEnabled: true
                preventStealing: true
                acceptedButtons: Qt.LeftButton
                cursorShape: Qt.SplitHCursor

                property bool dragging: false
                property real startX: 0
                property int startWidth: 0

                onPressed: mouse => {
                    if (mouse.button !== Qt.LeftButton) return
                    const p = mapToItem(null, mouse.x, mouse.y)
                    if (p.x < 0 || p.y < 0) return
                    dragging = true
                    startX = p.x
                    startWidth = win.sidebarWidth
                }
                onPositionChanged: mouse => {
                    if (!dragging) return
                    if (!(mouse.buttons & Qt.LeftButton)) {
                        dragging = false
                        return
                    }
                    const p = mapToItem(null, mouse.x, mouse.y)
                    if (p.x < 0 || p.y < 0) return
                    const minW = Math.round(170 * Theme.pt)
                    const maxW = Math.max(minW, Math.min(Math.round(420 * Theme.pt), Math.round(win.width * 0.45)))
                    win.sidebarWidth = Math.max(minW, Math.min(maxW, Math.round(startWidth + (p.x - startX))))
                }
                onReleased: mouse => {
                    if (!dragging) return
                    dragging = false
                    win.persistSidebarState()
                }
                onPressedChanged: {
                    if (!pressed && dragging) {
                        dragging = false
                        win.persistSidebarState()
                    }
                }
                onDoubleClicked: mouse => {
                    if (mouse.button !== Qt.LeftButton) return
                    dragging = false
                    win.sidebarWidth = Math.round(230 * Theme.pt)
                    win.persistSidebarState()
                }

                GTip {
                    visible: sidebarResizeHandle.containsMouse && !sidebarResizeHandle.dragging
                    text: "Drag to resize · double-click to reset"
                    x: 12
                    y: Math.max(16, Math.min(sidebarResizeHandle.height - 40, sidebarResizeHandle.mouseY + 14))
                }
            }
        }

        // Window outline + resize handles
        Rectangle {
            anchors.fill: parent; color: "transparent"
            border.color: Theme.glassEdge; border.width: 1
        }
        ChromeResizeEdges { anchors.fill: parent; window: win }
    }

    // ---- Sheets & Popups ----
    RepoSheet { id: repoSheet; win: win }
    PlanSheet { id: planSheet; win: win }
    BtrfsSheet { id: btrfsSheet; win: win }
    SnapshotBrowserSheet { id: browserSheet; win: win }
    ConsoleSheet { id: consoleSheet; win: win }
    OpLogSheet { id: opLogSheet; win: win }
    SettingsSheet { id: settingsSheet; win: win }
    HelpWindow { id: helpWindow }
    ConfirmSheet { id: confirm }
    Toast {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        z: 500
    }

    // ---- Headless screenshot & UI test automation (`--screenshot FILE`, `CAIRN_TEST=...`) ----
    readonly property string shotPath: cairn.env("CAIRN_SCREENSHOT")
    readonly property string testSteps: cairn.env("CAIRN_TEST")
    readonly property bool testing: shotPath !== "" || testSteps !== ""
    property var pendingSteps: []

    Timer {
        id: testTimer
        interval: 600
        onTriggered: {
            if (!win.status.repos) { testTimer.restart(); return }
            pendingSteps = win.testSteps ? win.testSteps.split(";").map(s => s.trim()).filter(s => s.length > 0) : []
            stepRunner.start()
        }
    }
    Timer {
        id: stepRunner
        interval: 260; repeat: true
        onTriggered: {
            if (pendingSteps.length === 0) {
                stepRunner.stop()
                if (win.shotPath !== "") {
                    cairn.grabWindows(win.shotPath)
                    Qt.quit()
                }
                return
            }
            const step = pendingSteps.shift()
            if (step.startsWith("page=")) {
                const rest = step.slice(5)
                const parts = rest.split(":")
                win.go(parts[0], parts[1] || "")
            } else if (step === "light") {
                Theme.mode = "light"
            } else if (step === "dark") {
                Theme.mode = "dark"
            } else if (step === "sheet=repo") {
                win.openNewRepo()
            } else if (step === "sheet=plan") {
                win.openNewPlan()
            } else if (step.startsWith("size=")) {
                const wh = step.slice(5).split("x").map(n => parseInt(n))
                if (wh.length === 2 && wh[0] > 0 && wh[1] > 0) { win.width = wh[0]; win.height = wh[1] }
            } else if (step.startsWith("edit=repo:")) {
                const r = win.repos.find(x => x.repo.id === step.slice(10))
                if (r) repoSheet.openEdit(r.repo)
            } else if (step.startsWith("edit=plan:")) {
                const pl = win.plans.find(x => (x.plan ? x.plan.id : x.id) === step.slice(10))
                if (pl) planSheet.openEdit(pl.plan ? pl.plan : pl)
            } else if (step === "sheet=btrfs") {
                win.openNewBtrfs()
            } else if (step === "sheet=settings") {
                settingsSheet.openSettings()
            } else if (step === "sheet=help") {
                helpWindow.openAt(0)
            } else if (step.startsWith("shot=")) {
                cairn.grabWindows(step.slice(5))
            }
        }
    }
}
