import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Interactive collapsible/expandable Snapshot Tree Browser & Restore sheet.
// Works identically for Restic snapshots (lazy on-demand `restic ls --no-lock`)
// and Btrfs snapshots (instant local CoW reflink restore).
Sheet {
    id: sh
    property var win
    property string mode: "restic" // "restic" | "btrfs"
    property string repoId: ""
    property string btrfsPlanId: ""
    property string snapshotId: ""
    property string snapshotLabel: ""
    property var rootNodes: []        // top-level tree roots [{name, path, kind, size, mtime}]
    property var childrenMap: ({})    // parentPath -> [SnapshotNode...]
    property var expandedMap: ({})    // path -> true
    property var loadingMap: ({})     // path -> true
    property var flatRows: []         // flattened visible tree rows for ListView
    property var selectedPaths: []
    property bool restoring: false
    property string errorText: ""

    title: "Browse & Restore — " + snapshotLabel
    width: Math.min(parent ? parent.width - 40 : 800, Math.round(760 * Theme.pt))

    readonly property bool anyLoading: Object.keys(loadingMap).length > 0

    function openRestic(repoId_, snap) {
        mode = "restic"; repoId = repoId_; btrfsPlanId = ""
        snapshotId = snap.snapshot_id; snapshotLabel = snap.short_id
        selectedPaths = []; errorText = ""; restoring = false
        childrenMap = ({}); expandedMap = ({}); loadingMap = ({}); flatRows = []
        filterField.text = ""
        targetField.text = ""

        const paths = (snap.paths || []).filter(p => p && p.trim().length > 0)
        if (paths.length > 0) {
            rootNodes = paths.map(p => {
                const clean = p.replace(/\/+$/, "") || "/"
                return { name: clean, path: clean, kind: "dir", size: 0, mtime: snap.time || "" }
            })
            open()
            // Auto-expand the first snapshot root so its files & subfolders appear right away
            expandPath(rootNodes[0].path)
        } else {
            rootNodes = []
            open()
            loadChildren("/")
        }
    }

    function openBtrfs(bplan, snap) {
        mode = "btrfs"; repoId = ""; btrfsPlanId = bplan.id
        snapshotId = snap.name; snapshotLabel = snap.name
        selectedPaths = []; errorText = ""; restoring = false
        childrenMap = ({}); expandedMap = ({}); loadingMap = ({}); flatRows = []; rootNodes = []
        filterField.text = ""
        targetField.text = ""
        open()
        loadChildren("/")
    }

    function setLoading(path, val) {
        const m = Object.assign({}, loadingMap)
        if (val) m[path] = true; else delete m[path]
        loadingMap = m
        rebuildRows()
    }

    function expandPath(path) {
        const ex = Object.assign({}, expandedMap)
        ex[path] = true
        expandedMap = ex
        if (childrenMap[path] === undefined) {
            loadChildren(path)
        } else {
            rebuildRows()
        }
    }

    function toggleExpand(path) {
        const ex = Object.assign({}, expandedMap)
        if (ex[path]) {
            delete ex[path]
            expandedMap = ex
            rebuildRows()
        } else {
            expandPath(path)
        }
    }

    function collapseAll() {
        expandedMap = ({})
        rebuildRows()
    }

    function loadChildren(path) {
        errorText = ""
        setLoading(path, true)
        const cmd = mode === "restic" ? "ls_snapshot" : "btrfs_ls"
        const args = mode === "restic"
            ? { repo_id: repoId, snapshot_id: snapshotId, path: path }
            : { plan_id: btrfsPlanId, snapshot: snapshotId, path: path }
        sh.win.api(cmd, args, r => {
            const cm = Object.assign({}, sh.childrenMap)
            cm[path] = (r && r.nodes) ? r.nodes : []
            sh.childrenMap = cm
            sh.setLoading(path, false)
        }, err => {
            sh.setLoading(path, false)
            sh.errorText = err
        })
    }

    function rebuildRows() {
        const out = []
        const q = filterField.text.trim().toLowerCase()

        function walk(nodes, depth) {
            for (const n of nodes) {
                const isDir = n.kind === "dir"
                const isExp = !!expandedMap[n.path]
                const isLoad = !!loadingMap[n.path]
                const match = !q || n.name.toLowerCase().indexOf(q) >= 0 || n.path.toLowerCase().indexOf(q) >= 0
                // Keep expanded ancestor directories visible while filtering so matches have context
                if (match || (isDir && isExp)) {
                    out.push({
                        rowType: "node",
                        name: n.name,
                        path: n.path,
                        kind: n.kind,
                        size: n.size || 0,
                        mtime: n.mtime || "",
                        depth: depth,
                        expanded: isExp,
                        loading: isLoad
                    })
                }
                if (isDir && isExp) {
                    if (isLoad) {
                        out.push({ rowType: "loading", path: n.path + "/__loading", depth: depth + 1 })
                    } else {
                        const kids = childrenMap[n.path] || []
                        if (kids.length === 0 && !q) {
                            out.push({ rowType: "empty", path: n.path + "/__empty", depth: depth + 1 })
                        } else {
                            walk(kids, depth + 1)
                        }
                    }
                }
            }
        }

        if (rootNodes.length > 0) {
            walk(rootNodes, 0)
        } else if (childrenMap["/"] !== undefined) {
            walk(childrenMap["/"], 0)
        }
        flatRows = out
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
                [{ text: "Show in Files", run: () => sh.win.cn.showInFiles(dest) }]
            )
        }, err => {
            sh.restoring = false
            sh.errorText = err
        })
    }

    ColumnLayout {
        width: parent.width
        spacing: 10

        // Top controls: filter + collapse all + loading + selection count
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            GField {
                id: filterField
                Layout.fillWidth: true
                placeholderText: "Filter loaded files and folders…"
                clearable: true
                onTextChanged: sh.rebuildRows()
            }
            PushButton {
                visible: sh.mode === "restic"
                text: "Open in Files"
                tip: "Mount this snapshot read-only via FUSE and open it directly in Grove / your file manager"
                onClicked: {
                    const p = sh.rootNodes.length > 0 ? sh.rootNodes[0].path : "/"
                    sh.win.toast.show("Opening mounted snapshot in Files…")
                    sh.win.api("open_snapshot_in_files", { repo_id: sh.repoId, snapshot_id: sh.snapshotId, path: p }, () => {})
                }
            }
            PushButton {
                text: "Collapse All"
                enabled: Object.keys(sh.expandedMap).length > 0
                tip: "Collapse all expanded folders"
                onClicked: sh.collapseAll()
            }
            BusyDots { visible: sh.anyLoading; running: sh.anyLoading }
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

        // Expandable tree view
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 340
            radius: Theme.radius
            color: Theme.field
            border.color: Theme.separator
            clip: true

            GLabel {
                visible: !sh.anyLoading && sh.flatRows.length === 0
                anchors.centerIn: parent; color: Theme.fgSecondary
                text: filterField.text.trim() ? "No loaded items match that filter." : "Empty snapshot."
            }

            ListView {
                id: lv
                anchors.fill: parent; anchors.margins: 4
                model: sh.flatRows; clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: GScrollBar {}
                KineticWheel { flickable: lv }
                delegate: Item {
                    required property var modelData
                    readonly property bool isNode: modelData.rowType === "node"
                    readonly property bool isDir: isNode && modelData.kind === "dir"
                    readonly property bool isSel: isNode && sh.selectedPaths.indexOf(modelData.path) >= 0
                    width: lv.width
                    height: isNode ? 30 : 26

                    Rectangle {
                        visible: isNode
                        anchors.fill: parent; radius: Theme.radius
                        color: isSel ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.16)
                             : nma.containsMouse ? Theme.hover : "transparent"
                    }

                    // Placeholder row for loading / empty subfolder
                    Row {
                        visible: !isNode
                        anchors.verticalCenter: parent.verticalCenter
                        x: 38 + (modelData.depth || 0) * 18
                        spacing: 6
                        BusyDots { visible: modelData.rowType === "loading"; running: visible; anchors.verticalCenter: parent.verticalCenter }
                        GLabel {
                            font.pixelSize: Theme.small; color: Theme.fgTertiary; font.italic: true
                            text: modelData.rowType === "loading" ? "Loading subfolder…" : "(Empty folder)"
                        }
                    }

                    // Tree node row
                    RowLayout {
                        visible: isNode
                        anchors.fill: parent; anchors.leftMargin: 6; anchors.rightMargin: 10; spacing: 6

                        GCheck {
                            checked: isSel
                            tip: "Include this " + (isDir ? "folder" : "file") + " in restore"
                            onToggled: sh.toggleSelect(modelData.path)
                        }

                        // Indentation spacer
                        Item { implicitWidth: (modelData.depth || 0) * 18; implicitHeight: 1 }

                        // Disclosure chevron (▸ / ▾) for directories
                        Item {
                            implicitWidth: 16; implicitHeight: 20
                            GLabel {
                                visible: isDir
                                anchors.centerIn: parent
                                font.pixelSize: Theme.small
                                color: Theme.fgSecondary
                                text: modelData.loading ? "…" : (modelData.expanded ? "▾" : "▸")
                            }
                        }

                        GIcon {
                            name: Theme.glyph(isDir ? "folder" : "text-x-generic|document-new")
                            size: 15
                            tint: isDir ? Theme.accent : Theme.fgSecondary
                        }
                        GLabel {
                            Layout.fillWidth: true
                            text: isNode ? (modelData.name + (isDir && modelData.depth > 0 ? "/" : "")) : ""
                            font.weight: isDir && (modelData.depth || 0) === 0 ? Font.DemiBold : Font.Normal
                        }
                        GLabel {
                            font.pixelSize: Theme.small; color: Theme.fgSecondary
                            text: isNode && !isDir ? Theme.fmtBytes(modelData.size) : ""
                        }
                        GLabel {
                            font.pixelSize: Theme.small; color: Theme.fgTertiary
                            text: isNode ? Theme.fmtDateTime(modelData.mtime) : ""
                        }
                    }

                    MouseArea {
                        id: nma
                        visible: isNode
                        anchors.left: parent.left; anchors.leftMargin: 30
                        anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: parent.bottom
                        hoverEnabled: true
                        cursorShape: isDir ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: { if (isDir) sh.toggleExpand(modelData.path) }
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
