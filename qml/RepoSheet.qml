import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Guided Add / Edit Repository wizard:
// First-class Hearth Cloud Drives (rclone) picker with remote folder browser,
// plus Local, SFTP, and S3/B2/REST/Custom URIs, keyring password generator,
// live Test Connection, and scheduled maintenance timers.
Sheet {
    id: sh
    property var win
    property bool editing: false
    property string repoId: ""
    property int destTab: 0 // 0 Hearth rclone, 1 Local, 2 SFTP, 3 Other URI
    property string selectedRemote: ""
    property string selectedSource: "rclone" // "hearth_google" | "rclone"
    property string selectedHearthId: ""
    property string selectedHearthEmail: ""
    property bool selectedNeedsBucket: false
    property var remoteDirs: []
    property string listedBasePath: ""
    property bool loadingDirs: false
    property bool showBrowser: false
    property bool testing: false
    property bool saving: false
    property var testResult: null
    property string errorText: ""
    property bool showPassword: false
    // Environment variables for restic (not shown in the form): kept as they
    // are on save, which replaces the whole repository record.
    property var keepEnv: ({})

    title: editing ? "Edit Repository" : "Add Repository"
    width: Math.min(parent ? parent.width - 40 : 680, Math.round(640 * Theme.pt))

    readonly property var rcloneInfo: (win && win.status && win.status.rclone) ? win.status.rclone : { available: false, remotes: [], hearth_available: false }
    readonly property var remotes: rcloneInfo.remotes || []
    readonly property var hearthInfo: (win && win.status && win.status.hearth_accounts) ? win.status.hearth_accounts : { available: false, google_accounts: [] }
    readonly property var googleAccounts: hearthInfo.google_accounts || []
    // Unified list shown in the Hearth Cloud Drive picker: Hearth Internet Accounts (Google Drive) first, then rclone remotes!
    readonly property var cloudChoices: {
        const list = []
        for (const g of googleAccounts) {
            list.push({
                source: "hearth_google",
                id: g.id,
                name: g.email || g.name,
                title: "Google Drive (Hearth Account)",
                summary: g.signed_out ? "Signed out — sign in again" : g.can_drive ? "Ready via Hearth Internet Accounts" : "Needs Drive permission",
                icon: "folder-gdrive|folder-cloud",
                signed_out: !!g.signed_out,
                can_drive: !!g.can_drive,
                needs_bucket: false
            })
        }
        for (const r of remotes) {
            list.push({
                source: "rclone",
                id: r.name,
                name: r.name,
                title: r.title,
                summary: r.summary || "",
                icon: r.icon || "folder-cloud",
                signed_out: false,
                can_drive: true,
                needs_bucket: !!r.needs_bucket
            })
        }
        return list
    }

    // While waiting for user to finish adding a drive in Hearth Settings, poll rclone config
    Timer {
        id: hearthPoll
        interval: 2500; repeat: true; running: false
        onTriggered: sh.win.cn.refresh()
    }
    onClosed: hearthPoll.stop()

    function autoNameFor(item) {
        if (item.source === "hearth_google") return "Google Drive (" + item.name + ")"
        if (!item.title || item.name.toLowerCase().indexOf(item.title.toLowerCase()) >= 0) return item.name
        return item.title + " (" + item.name + ")"
    }

    function selectCloudChoice(item, autoName) {
        selectedSource = item.source
        selectedNeedsBucket = !!item.needs_bucket
        errorText = ""; testResult = null
        if (item.source === "hearth_google") {
            selectedHearthId = item.id
            selectedHearthEmail = item.name
            selectedRemote = ""
        } else {
            selectedRemote = item.name
            selectedHearthId = ""
            selectedHearthEmail = ""
        }
        if (autoName) nameField.text = autoNameFor(item)
        showBrowser = false; remoteDirs = []; listedBasePath = ""
        if (!editing) {
            if (selectedNeedsBucket) {
                rclonePathField.text = ""
                // Immediately list existing buckets so user can click one instead of hitting duplicate_bucket_name
                browseRemote("")
            } else if (!rclonePathField.text.trim()) {
                rclonePathField.text = "Backups/cairn"
            }
        }
    }

    function openNew() {
        editing = false; repoId = ""; errorText = ""; testResult = null; testing = false; saving = false
        showBrowser = false; remoteDirs = []; showPassword = false
        destTab = 0
        nameField.text = ""
        if (cloudChoices.length > 0) {
            selectCloudChoice(cloudChoices[0], true)
        } else {
            selectedSource = "rclone"; selectedRemote = ""; selectedHearthId = ""; selectedHearthEmail = ""
        }
        rclonePathField.text = "Backups/cairn"
        uriField.text = ""
        pwField.text = ""
        pwSourceSeg.current = 0
        pwFileField.text = ""
        initCheck.checked = true
        pruneSwitch.checked = false
        pruneCalField.text = "Sun *-*-* 03:30:00"
        checkSwitch.checked = false
        checkCalField.text = "Mon *-*-* 04:00:00"
        checkSubField.text = "5%"
        pruneUnusedField.text = "5%"
        autoUnlockCheck.checked = true
        repoFlagsField.text = ""
        keepEnv = ({})
        open()
        nameField.forceActiveFocus()
    }

    function openEdit(r) {
        editing = true; repoId = r.id; errorText = ""; testResult = null; testing = false; saving = false
        showBrowser = false; remoteDirs = []; showPassword = false
        destTab = (r.kind === "rclone" || r.kind === "hearth_google") ? 0 : r.kind === "local" ? 1 : r.kind === "sftp" ? 2 : 3
        nameField.text = r.name || ""
        selectedSource = r.kind === "hearth_google" ? "hearth_google" : "rclone"
        selectedHearthId = r.hearth_account_id || ""
        selectedHearthEmail = r.hearth_email || ""
        selectedRemote = r.rclone_remote || ""
        rclonePathField.text = r.rclone_path || ""
        uriField.text = r.uri || ""
        pwField.text = ""
        pwSourceSeg.current = r.password_source === "file" ? 1 : 0
        pwFileField.text = r.password_file || ""
        initCheck.checked = false
        pruneSwitch.checked = r.prune_policy ? r.prune_policy.enabled === true : false
        pruneCalField.text = (r.prune_policy && r.prune_policy.calendar) ? r.prune_policy.calendar : "Sun *-*-* 03:30:00"
        checkSwitch.checked = r.check_policy ? r.check_policy.enabled === true : false
        checkCalField.text = (r.check_policy && r.check_policy.calendar) ? r.check_policy.calendar : "Mon *-*-* 04:00:00"
        checkSubField.text = (r.check_policy && r.check_policy.read_data_subset) ? r.check_policy.read_data_subset : "5%"
        pruneUnusedField.text = (r.prune_policy && r.prune_policy.max_unused) ? r.prune_policy.max_unused : "5%"
        autoUnlockCheck.checked = r.auto_unlock !== false
        repoFlagsField.text = (r.flags || []).join(" ")
        keepEnv = r.env || ({})
        open()
    }

    function buildRepoObj() {
        const kind = destTab === 0 ? (selectedSource === "hearth_google" ? "hearth_google" : "rclone")
                   : destTab === 1 ? "local"
                   : destTab === 2 ? "sftp" : "custom"
        let uri = uriField.text.trim()
        if (kind === "hearth_google") {
            const p = rclonePathField.text.trim().replace(/^\/+/, "")
            uri = selectedHearthId ? ("rclone:hearthgdrive:" + p) : ""
        } else if (kind === "rclone") {
            const p = rclonePathField.text.trim().replace(/^\/+/, "")
            uri = selectedRemote ? ("rclone:" + selectedRemote + ":" + p) : ""
        } else if (kind === "sftp" && uri && !uri.startsWith("sftp:")) {
            uri = "sftp:" + uri
        }
        return {
            id: editing ? repoId : "",
            name: nameField.text.trim(),
            kind: kind,
            hearth_account_id: kind === "hearth_google" ? selectedHearthId : "",
            hearth_email: kind === "hearth_google" ? selectedHearthEmail : "",
            rclone_remote: kind === "rclone" ? selectedRemote : "",
            rclone_path: (kind === "rclone" || kind === "hearth_google") ? rclonePathField.text.trim() : "",
            uri: uri,
            password_source: pwSourceSeg.current === 1 ? "file" : "keyring",
            password_file: pwSourceSeg.current === 1 ? pwFileField.text.trim() : "",
            env: keepEnv,
            flags: repoFlagsField.text.trim().split(/\s+/).filter(f => f.length > 0),
            auto_unlock: autoUnlockCheck.checked,
            prune_policy: { enabled: pruneSwitch.checked, calendar: pruneCalField.text.trim() || "Sun *-*-* 03:30:00", max_unused: pruneUnusedField.text.trim() || "5%" },
            check_policy: { enabled: checkSwitch.checked, calendar: checkCalField.text.trim() || "Mon *-*-* 04:00:00", read_data_subset: checkSubField.text.trim() }
        }
    }

    function browseRemote(path) {
        if (selectedSource === "hearth_google") {
            if (!selectedHearthId) return
            showBrowser = true; loadingDirs = true
            sh.win.api("hearth_google_ls", { account_id: selectedHearthId, path: path || "" }, r => {
                sh.loadingDirs = false
                sh.remoteDirs = (r && r.dirs) ? r.dirs : []
                sh.listedBasePath = (r && r.listed_path !== undefined) ? r.listed_path : ""
            }, err => {
                sh.loadingDirs = false
                sh.errorText = err
            })
            return
        }
        if (!selectedRemote) return
        showBrowser = true
        loadingDirs = true
        sh.win.api("rclone_ls", { remote: selectedRemote, path: path || "" }, r => {
            sh.loadingDirs = false
            sh.remoteDirs = (r && r.dirs) ? r.dirs : []
            sh.listedBasePath = (r && r.listed_path !== undefined) ? r.listed_path : ""
        }, err => {
            sh.loadingDirs = false
            sh.errorText = err
        })
    }

    function runTest() {
        errorText = ""; testResult = null; testing = true
        const repo = buildRepoObj()
        sh.win.api("test_repo", { repo: repo, password: pwField.text }, r => {
            sh.testing = false
            sh.testResult = r
            if (r && r.ok) initCheck.checked = !r.initialized
        }, err => {
            sh.testing = false
            sh.errorText = err
        })
    }

    function save() {
        errorText = ""
        const repo = buildRepoObj()
        if (!repo.name) { errorText = "Enter a repository name."; return }
        if (!repo.uri) { errorText = destTab === 0 ? "Select a Hearth Google Drive account or rclone cloud drive." : "Enter a repository destination."; return }
        if (!editing && repo.password_source === "keyring" && !pwField.text) {
            errorText = "Enter or generate a repository encryption password."; return
        }
        saving = true
        sh.win.api("save_repo", { repo: repo, password: pwField.text, init: initCheck.checked }, saved => {
            sh.saving = false
            sh.close()
            sh.win.toast.show((sh.editing ? "Updated" : initCheck.checked ? "Initialized" : "Added") + " repository “" + saved.name + "”")
            sh.win.go("repo", saved.id)
        }, err => {
            sh.saving = false
            sh.errorText = err
        })
    }

    Flickable {
        id: sf
        width: parent.width
        height: Math.min(contentHeight, sh.parent ? sh.parent.height - 230 : 480)
        contentWidth: width
        contentHeight: form.implicitHeight + 6
        clip: true
        ScrollBar.vertical: GScrollBar {}
        KineticWheel { flickable: sf }

        ColumnLayout {
            id: form
            width: sf.width - 8
            spacing: 10

            Segmented {
                Layout.fillWidth: true
                current: sh.destTab
                model: [
                    { text: "Hearth Cloud Drive", tip: "Any cloud drive configured in Hearth / rclone (Google Drive, B2, S3, SFTP, OneDrive, Dropbox…)" },
                    { text: "Local Disk", tip: "External USB drive, NAS mount, or local directory" },
                    { text: "SFTP / SSH", tip: "Direct restic SFTP backend (sftp:user@host:/path)" },
                    { text: "Other URI", tip: "S3, Backblaze B2, rest-server, or custom restic URI" }
                ]
                onPicked: i => { sh.destTab = i; sh.testResult = null; sh.errorText = "" }
            }

            GLabel { text: "Repository Name"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
            GField { id: nameField; Layout.fillWidth: true; placeholderText: "e.g. Backblaze B2, Home NAS, Google Drive" }

            // ---- Tab 0: Hearth Cloud Drive (rclone) ----
            ColumnLayout {
                visible: sh.destTab === 0
                Layout.fillWidth: true
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    GLabel { Layout.fillWidth: true; text: "Hearth Google Drive & Cloud Drives (rclone)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    GButton {
                        text: sh.rcloneInfo.hearth_available ? "Add Drive in Hearth…" : "Refresh"
                        iconName: sh.rcloneInfo.hearth_available ? "list-add" : "view-refresh"
                        tip: sh.rcloneInfo.hearth_available ? "Opens Hearth Settings › Internet Accounts › Cloud Drives wizard" : "Re-read rclone remotes"
                        onClicked: {
                            if (sh.rcloneInfo.hearth_available) {
                                sh.win.api("open_hearth_cloud_drives", { arg: "clouddrives:add" })
                                hearthPoll.start()
                                sh.win.toast.show("Add your cloud drive in Hearth Settings — it will appear here automatically.")
                            } else {
                                sh.win.cn.refresh()
                            }
                        }
                    }
                    GButton { iconName: "view-refresh"; tip: "Reload Hearth accounts and rclone remotes"; onClicked: sh.win.cn.refresh() }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: Math.min(164, Math.max(46, sh.cloudChoices.length === 0 ? emptyCloudLbl.implicitHeight + 20 : remCol.implicitHeight + 8))
                    radius: Theme.radius
                    color: Theme.field
                    border.color: Theme.separator
                    clip: true

                    GLabel {
                        id: emptyCloudLbl
                        visible: sh.cloudChoices.length === 0
                        anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 10
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        color: Theme.fgSecondary; font.pixelSize: Theme.small
                        text: sh.rcloneInfo.available ? "No Hearth Google accounts or rclone cloud drives yet. Click Add Drive in Hearth… above." : "rclone is not installed."
                    }
                    Flickable {
                        id: cloudFlick
                        anchors.fill: parent; anchors.margins: 4
                        contentHeight: remCol.implicitHeight; clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: GScrollBar {}
                        KineticWheel { flickable: cloudFlick }
                        Column {
                            id: remCol; width: parent.width; spacing: 2
                            Repeater {
                                model: sh.cloudChoices
                                Rectangle {
                                    required property var modelData
                                    readonly property bool sel: modelData.source === "hearth_google"
                                        ? (sh.selectedSource === "hearth_google" && sh.selectedHearthId === modelData.id)
                                        : (sh.selectedSource === "rclone" && sh.selectedRemote === modelData.name)
                                    width: parent.width; height: 40; radius: Theme.radius
                                    color: sel ? Theme.accent : rma.containsMouse ? Theme.hover : "transparent"
                                    MouseArea {
                                        id: rma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                        onClicked: sh.selectCloudChoice(modelData, !sh.editing)
                                    }
                                    RowLayout {
                                        anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                                        GIcon { name: Theme.glyph(modelData.icon || "folder-cloud"); size: 18; tint: sel ? Theme.accentText : Theme.fgSecondary }
                                        GLabel { text: modelData.name; font.weight: Font.DemiBold; color: sel ? Theme.accentText : Theme.fg }
                                        GLabel {
                                            id: cloudSumLbl
                                            Layout.fillWidth: true; font.pixelSize: Theme.small
                                            color: sel ? Qt.rgba(1,1,1,0.82) : Theme.fgSecondary
                                            text: modelData.title + (modelData.summary ? " · " + modelData.summary : "")
                                            GTip { text: cloudSumLbl.text; visible: cloudSumHover.hovered && cloudSumLbl.truncated }
                                            HoverHandler { id: cloudSumHover }
                                        }
                                        PushButton {
                                            visible: modelData.source === "hearth_google" && (modelData.signed_out || !modelData.can_drive)
                                            text: "Sign In"
                                            tip: "Re-authenticate this Google account in Hearth Internet Accounts"
                                            onClicked: sh.win.api("hearth_google_signin", { account_id: modelData.id }, () => { hearthPoll.start(); sh.win.toast.show("Finish signing in in your browser…") })
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true; spacing: 8
                    GField {
                        id: rclonePathField; Layout.fillWidth: true
                        placeholderText: sh.selectedNeedsBucket ? "your-bucket-name/cairn (pick an existing bucket below)" : "Folder path on remote (e.g. Backups/cairn)"
                    }
                    PushButton {
                        text: sh.loadingDirs ? "Loading…" : (sh.selectedNeedsBucket ? "List Buckets" : "Browse Folders")
                        enabled: ((sh.selectedSource === "hearth_google" && sh.selectedHearthId !== "") || (sh.selectedSource === "rclone" && sh.selectedRemote !== "")) && !sh.loadingDirs
                        tip: sh.selectedNeedsBucket ? "List existing buckets & folders on this B2/S3 remote" : "List existing folders on the selected drive"
                        onClicked: sh.browseRemote(rclonePathField.text)
                    }
                }

                // Inline remote bucket / folder picker
                Rectangle {
                    visible: sh.showBrowser
                    Layout.fillWidth: true
                    implicitHeight: Math.min(140, Math.max(40, sh.loadingDirs ? 40 : sh.remoteDirs.length === 0 ? emptyDirsLbl.implicitHeight + 20 : dirCol.implicitHeight + 16))
                    radius: Theme.radius; color: Theme.window; border.color: Theme.separator; clip: true
                    GLabel {
                        visible: sh.loadingDirs
                        anchors.centerIn: parent; font.pixelSize: Theme.small; color: Theme.fgSecondary
                        text: sh.selectedNeedsBucket ? "Listing buckets…" : "Listing folders…"
                    }
                    GLabel {
                        id: emptyDirsLbl
                        visible: !sh.loadingDirs && sh.remoteDirs.length === 0
                        anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 10
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        font.pixelSize: Theme.small; color: Theme.fgSecondary
                        text: sh.selectedNeedsBucket && !sh.listedBasePath
                            ? "No existing buckets found — enter a globally unique bucket name above (e.g. myname-cairn-backups)."
                            : "No subfolders here yet (Cairn will create this folder on init)."
                    }
                    Column {
                        id: dirCol
                        visible: !sh.loadingDirs && sh.remoteDirs.length > 0
                        anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 8; y: 8; spacing: 6
                        readonly property bool looksLikeRestic: sh.remoteDirs.indexOf("data") >= 0 && sh.remoteDirs.indexOf("keys") >= 0 && sh.remoteDirs.indexOf("snapshots") >= 0
                        onLooksLikeResticChanged: if (looksLikeRestic && !sh.editing) initCheck.checked = false
                        RowLayout {
                            width: parent.width; spacing: 8
                            GLabel {
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap; elide: Text.ElideNone
                                font.pixelSize: Theme.caption
                                font.weight: dirCol.looksLikeRestic ? Font.DemiBold : Font.Normal
                                color: dirCol.looksLikeRestic ? Theme.good : Theme.fgSecondary
                                text: dirCol.looksLikeRestic
                                    ? ("Existing restic repository detected in /" + sh.listedBasePath + " — ready to import!")
                                    : (sh.selectedNeedsBucket && !sh.listedBasePath
                                        ? "Existing buckets (click one to pick it or browse inside):"
                                        : ("Folders in /" + sh.listedBasePath + ":"))
                            }
                            GButton {
                                visible: sh.listedBasePath !== ""
                                text: "↑ Up"
                                tip: "Go up one folder"
                                onClicked: {
                                    const idx = sh.listedBasePath.lastIndexOf("/")
                                    const up = idx > 0 ? sh.listedBasePath.slice(0, idx) : ""
                                    rclonePathField.text = up
                                    sh.browseRemote(up)
                                }
                            }
                        }
                        Flow {
                            visible: !dirCol.looksLikeRestic
                            width: parent.width; spacing: 6
                            Repeater {
                                model: sh.remoteDirs
                                PushButton {
                                    required property string modelData
                                    text: modelData + "/"
                                    onClicked: {
                                        const base = sh.listedBasePath ? (sh.listedBasePath + "/" + modelData) : modelData
                                        rclonePathField.text = base
                                        sh.browseRemote(base)
                                    }
                                }
                            }
                        }
                        GLabel {
                            visible: !dirCol.looksLikeRestic && !sh.editing && initCheck.checked && sh.listedBasePath !== "" && sh.remoteDirs.length > 0
                            width: parent.width
                            wrapMode: Text.WordWrap; elide: Text.ElideNone
                            font.pixelSize: Theme.caption; color: Theme.warn
                            text: "Tip: Click into a subfolder above if your existing restic repo is inside it, or append a new folder name (e.g. /cairn) to initialize a separate repo."
                        }
                    }
                }
            }

            // ---- Tabs 1-3: Local / SFTP / Custom URI ----
            ColumnLayout {
                visible: sh.destTab !== 0
                Layout.fillWidth: true
                spacing: 6
                GLabel {
                    font.pixelSize: Theme.small; color: Theme.fgSecondary
                    text: sh.destTab === 1 ? "Local Repository Folder" : sh.destTab === 2 ? "SFTP Destination (user@host:/path/to/repo)" : "Restic Repository URI"
                }
                RowLayout {
                    Layout.fillWidth: true; spacing: 8
                    GField {
                        id: uriField
                        Layout.fillWidth: true
                        placeholderText: sh.destTab === 1 ? "/mnt/backup/cairn-repo" : sh.destTab === 2 ? "sftp:ben@nas.local:/backups/cairn" : "s3:https://... or rest:https://... or b2:bucket:path"
                    }
                    PushButton {
                        visible: sh.destTab === 1
                        text: "Choose Folder…"
                        tip: "Browse for a local or mounted drive folder"
                        onClicked: Async.call(sh.win.cn, k => sh.win.cn.chooseFolder(k, uriField.text), r => { if (r && r.folder) uriField.text = r.folder })
                    }
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

            // ---- Encryption Password ----
            RowLayout {
                Layout.fillWidth: true
                GLabel { Layout.fillWidth: true; text: "Repository Encryption Password"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                Segmented {
                    id: pwSourceSeg
                    model: [
                        { text: "System Keyring", tip: "Store password securely in Hearth / OS keyring" },
                        { text: "Password File", tip: "Read password from a local file" }
                    ]
                    onPicked: i => pwSourceSeg.current = i
                }
            }

            RowLayout {
                visible: pwSourceSeg.current === 0
                Layout.fillWidth: true; spacing: 8
                GField {
                    id: pwField
                    Layout.fillWidth: true
                    echoMode: sh.showPassword ? TextInput.Normal : TextInput.Password
                    placeholderText: sh.editing ? "Leave blank to keep existing saved password" : "Enter or generate a strong encryption password"
                }
                GButton {
                    iconName: sh.showPassword ? "view-hidden|password-show-off" : "view-visible|password-show-on"
                    tip: sh.showPassword ? "Hide password" : "Show password"
                    onClicked: sh.showPassword = !sh.showPassword
                }
                PushButton {
                    text: "Generate"
                    tip: "Generate a strong random restic repository password"
                    onClicked: sh.win.api("generate_password", {}, r => { if (r && r.password) { pwField.text = r.password; sh.showPassword = true } })
                }
                GButton {
                    iconName: "edit-copy"
                    enabled: pwField.text !== ""
                    tip: "Copy password (save a recovery copy in your password manager!)"
                    onClicked: { sh.win.cn.copyText(pwField.text); sh.win.toast.show("Password copied — store a recovery copy safely!") }
                }
            }

            GField {
                visible: pwSourceSeg.current === 1
                id: pwFileField
                Layout.fillWidth: true
                placeholderText: "/path/to/restic-password.txt"
            }

            // ---- Maintenance timers ----
            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }
            GLabel { text: "Automated Repository Maintenance (optional)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                GSwitch { id: pruneSwitch; tip: "Schedule automatic restic prune timer" }
                GLabel { text: "Scheduled Prune"; width: 120 }
                GField { id: pruneCalField; enabled: pruneSwitch.checked; Layout.fillWidth: true; placeholderText: "Sun *-*-* 03:30:00"; tip: "When to prune: a systemd OnCalendar time (e.g. Sun *-*-08..14 03:30:00 is the second Sunday of each month)" }
                GField { id: pruneUnusedField; enabled: pruneSwitch.checked; implicitWidth: 72; placeholderText: "5%"; tip: "Prune repacks data only once more than this share of the repository is unused (restic --max-unused). Higher means fewer uploads and downloads, lower means less wasted space" }
            }
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                GSwitch { id: checkSwitch; tip: "Schedule automatic restic integrity check timer" }
                GLabel { text: "Scheduled Check"; width: 120 }
                GField { id: checkCalField; enabled: checkSwitch.checked; Layout.fillWidth: true; placeholderText: "Mon *-*-* 04:00:00"; tip: "When to check: a systemd OnCalendar time (e.g. Mon *-*-01..07 04:00:00 is the first Monday of each month)" }
                GField { id: checkSubField; enabled: checkSwitch.checked; implicitWidth: 72; placeholderText: "5%"; tip: "Share of the backed-up data to download and verify on each check (restic --read-data-subset). Each check reads a different part, so 5% monthly covers everything in about 20 months" }
            }
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                GCheck { id: autoUnlockCheck; text: "Remove stale locks automatically"; tip: "Before each run, clear restic locks left by a crashed or killed run (restic unlock). Turn off if other computers write to this repository at the same time" }
                GField { id: repoFlagsField; Layout.fillWidth: true; placeholderText: "Extra restic flags (e.g. --limit-upload 5000)"; tip: "Flags added to every restic command for this repository, separated by spaces" }
            }

            // ---- Test result & Init toggle ----
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                GCheck { id: initCheck; text: "Initialize restic repository if new"; tip: "Run `restic init` automatically when saving" }
                Item { Layout.fillWidth: true }
                PushButton {
                    text: sh.testing ? "Testing…" : "Test Connection"
                    enabled: !sh.testing
                    tip: "Verify reachability and check whether a restic repo already exists here"
                    onClicked: sh.runTest()
                }
            }

            Rectangle {
                visible: sh.testResult !== null
                Layout.fillWidth: true
                implicitHeight: trLbl.implicitHeight + 16
                radius: Theme.radius
                color: sh.testResult && sh.testResult.ok ? Qt.rgba(Theme.good.r, Theme.good.g, Theme.good.b, 0.14) : Qt.rgba(Theme.danger.r, Theme.danger.g, Theme.danger.b, 0.14)
                GLabel {
                    id: trLbl; anchors.fill: parent; anchors.margins: 8; wrapMode: Text.WordWrap; elide: Text.ElideNone; font.pixelSize: Theme.small
                    color: sh.testResult && sh.testResult.ok ? Theme.good : Theme.danger
                    text: sh.testResult ? ((sh.testResult.remote_info ? sh.testResult.remote_info + " — " : "") + sh.testResult.message) : ""
                }
            }
        }
    }

    GLabel { visible: sh.errorText !== ""; width: parent.width; wrapMode: Text.WordWrap; elide: Text.ElideNone; color: Theme.danger; text: sh.errorText }

    Rectangle { width: parent.width; height: 1; color: Theme.separator }

    RowLayout {
        width: parent.width; spacing: 8
        Item { Layout.fillWidth: true }
        PushButton { text: "Cancel"; onClicked: sh.close() }
        PushButton {
            text: sh.saving ? "Saving…" : (sh.editing ? "Save Changes" : initCheck.checked ? "Save & Initialize" : "Save Repository")
            primary: true; enabled: !sh.saving
            onClicked: sh.save()
        }
    }
}
