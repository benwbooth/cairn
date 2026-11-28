import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Interactive Snapshot File Browser & Restore sheet — works identically for both
// Restic snapshots (`restic ls` + `restic restore`) and Btrfs snapshots (direct CoW reflink restore)!
Sheet {
    id: sh
    property var win
    property string mode: "restic" // "restic" | "btrfs"
    property string repoId: ""
    property string btrfsPlanId: ""
    property string snapshotId: ""
    property string snapshotLabel: ""
    property string currentPath: "/"
    property var nodes: []
    property var selectedPaths: []
    property bool loading: false
    property bool restoring: false
    property string errorText: ""

    title: "Browse & Restore — " + snapshotLabel
    width: Math.min(parent ? parent.width - 40 : 760, Math.round(720 * Theme.pt))

    function openRestic(repoId_, snap) {
        mode = "restic"; repoId = repoId_; btrfsPlanId = ""
        snapshotId = snap.snapshot_id; snapshotLabel = snap.short_id
        currentPath = "/"; selectedPaths = []; errorText = ""; restoring = false
        targetField.text = ""
        open()
        loadDir("/")
    }

    function openBtrfs(bplan, snap) {
        mode = "btrfs"; repoId = ""; btrfsPlanId = bplan.id
        snapshotId = snap.name; snapshotLabel = snap.name
        currentPath = "/"; selectedPaths = []; errorText = ""; restoring = false
        targetField.text = ""
        open()
        loadDir("/")
    }

    function loadDir(p) {
        currentPath = p || "/"
        loading = true; errorText = ""
        const cmd = mode === "restic" ? "ls_snapshot" : "btrfs_ls"
        const args = mode === "restic"
            ? { repo_id: repoId, snapshot_id: snapshotId, path: currentPath }
            : { plan_id: btrfsPlanId, snapshot: snapshotId, path: currentPath }
        sh.win.api(cmd, args, r => {
            sh.loading = false
            sh.nodes = (r && r.nodes) ? r.nodes : []
        }, err => {
            sh.loading = false
            sh.errorText = err
        })
    }

    function goUp() {
        if (currentPath === "/" || currentPath === "") return
        const idx = currentPath.lastIndexOf("/")
        loadDir(idx <= 0 ? "/" : currentPath.slice(0, idx))
    }

    function toggleSelect(path) {
        if (selectedPaths.indexOf(path) >= 0) selectedPaths = selectedPaths.filter(x => x !== path)
        else { const n = selectedPaths.slice(); n.push(path); selectedPaths = n }
    }

    function doRestore() {
        const dest = targetField.text.trim()
        if (!dest) { errorText = "Choose a destination folder to restore into."; return }
        errorText = ""; restoring = true
        const cmd = mode === "restic" ? "restore_snapshot" : "btrfs_restore"
        const args = mode === "restic"
            ? { repo_id: repoId, snapshot_id: snapshotId, target: dest, includes: selectedPaths }
            : { plan_id: btrfsPlanId, snapshot: snapshotId, target: dest, paths: selectedPaths }
        sh.win.api(cmd, args, r => {
            sh.restoring = false
            sh.close()
            sh.win.toast.show(
                "Restored into " + dest,
                [{ label: "Show in Files", run: () => sh.win.cn.showInFiles(dest) }]
            )
        }, err => {
            sh.restoring = false
            sh.errorText = err
        })
    }

    ColumnLayout {
        width: parent.width
        spacing: 10

        // Path breadcrumb bar
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            GButton {
                iconName: "go-up"
                enabled: sh.currentPath !== "/" && sh.currentPath !== ""
                tip: "Up one folder"
                onClicked: sh.goUp()
            }
            Rectangle {
                Layout.fillWidth: true; height: 28; radius: Theme.radius
                color: Theme.field; border.color: Theme.separator
                GLabel {
                    anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10
                    verticalAlignment: Text.AlignVCenter
                    font.family: Theme.mono; font.pixelSize: Theme.small
                    text: sh.currentPath || "/"
                }
            }
            BusyDots { visible: sh.loading; running: sh.loading }
            GLabel {
                visible: sh.selectedPaths.length > 0
                font.pixelSize: Theme.small; color: Theme.accent; font.weight: Font.DemiBold
                text: sh.selectedPaths.length + " selected"
            }
            GButton {
                visible: sh.selectedPaths.length > 0
                text: "Clear"
                tip: "Clear selection (restore entire snapshot)"
                onClicked: sh.selectedPaths = []
            }
        }

        // File list
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 300
            radius: Theme.radius
            color: Theme.field
            border.color: Theme.separator
            clip: true

            GLabel {
                visible: !sh.loading && sh.nodes.length === 0
                anchors.centerIn: parent; color: Theme.fgSecondary
                text: "Empty folder."
            }

            ListView {
                id: lv
                anchors.fill: parent; anchors.margins: 4
                model: sh.nodes; clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: GScrollBar {}
                KineticWheel { flickable: lv }
                delegate: Item {
                    required property var modelData
                    readonly property bool isDir: modelData.kind === "dir"
                    readonly property bool isSel: sh.selectedPaths.indexOf(modelData.path) >= 0
                    width: lv.width; height: 32
                    Rectangle {
                        anchors.fill: parent; radius: Theme.radius
                        color: isSel ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.16) : nma.containsMouse ? Theme.hover : "transparent"
                    }
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 10; spacing: 8
                        GCheck {
                            checked: isSel
                            tip: "Include this item in restore"
                            onToggled: sh.toggleSelect(modelData.path)
                        }
                        GIcon { name: isDir ? "folder" : "text-x-generic|document-new"; size: 16; tint: isDir ? Theme.accent : Theme.fgSecondary }
                        GLabel { Layout.fillWidth: true; text: modelData.name + (isDir ? "/" : "") }
                        GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: isDir ? "" : Theme.fmtBytes(modelData.size) }
                        GLabel { font.pixelSize: Theme.small; color: Theme.fgTertiary; text: Theme.fmtDateTime(modelData.mtime) }
                    }
                    MouseArea {
                        id: nma
                        anchors.left: parent.left; anchors.leftMargin: 34
                        anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: parent.bottom
                        hoverEnabled: true; cursorShape: isDir ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: { if (isDir) sh.loadDir(modelData.path) }
                    }
                }
            }
        }

        // Target destination & Restore button
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            GField { id: targetField; Layout.fillWidth: true; placeholderText: "Restore destination folder (e.g. /tmp/restore)" }
            PushButton {
                text: "Choose Folder…"
                tip: "Pick destination folder"
                onClicked: Async.call(sh.win.cn, k => sh.win.cn.chooseFolder(k, targetField.text), r => { if (r && r.folder) targetField.text = r.folder })
            }
        }

        GLabel { visible: sh.errorText !== ""; Layout.fillWidth: true; wrapMode: Text.WordWrap; elide: Text.ElideNone; color: Theme.danger; text: sh.errorText }

        RowLayout {
            Layout.fillWidth: true; spacing: 8
            GLabel {
                Layout.fillWidth: true; font.pixelSize: Theme.small; color: Theme.fgSecondary
                text: sh.selectedPaths.length > 0
                    ? ("Will restore " + sh.selectedPaths.length + " selected item(s)" + (sh.mode === "btrfs" ? " (instant CoW reflink)" : ""))
                    : ("No items ticked — will restore the entire snapshot" + (sh.mode === "btrfs" ? " (instant CoW reflink)" : ""))
            }
            PushButton { text: "Close"; onClicked: sh.close() }
            PushButton {
                text: sh.restoring ? "Restoring…" : (sh.selectedPaths.length > 0 ? "Restore Selected" : "Restore All")
                primary: true; enabled: !sh.restoring
                onClicked: sh.doRestore()
            }
        }
    }
}
