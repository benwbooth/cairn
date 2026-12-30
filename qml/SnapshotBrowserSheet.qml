import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Interactive collapsible/expandable Snapshot Tree Browser & Restore sheet.
// - Lazy on-demand subfolder loading via persistent read-only FUSE `restic mount`
//   (with automatic fallback to `restic ls --no-lock`) and instant Btrfs browsing.
// - Clicking a folder (or its checkbox) selects/deselects everything underneath it;
//   click the ▸/▾ chevron or double-click a folder to expand/collapse.
// - Shift+click selects a range of visible files and folders.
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
    property var selectedPaths: []    // canonical selected paths (a folder covers all descendants)
    property int lastAnchorIndex: -1  // anchor index in flatRows for Shift+click range selection
    property bool restoring: false
    property string errorText: ""

    title: "Browse & Restore — " + snapshotLabel
    width: Math.min(parent ? parent.width - 40 : 800, Math.round(760 * Theme.pt))

    readonly property bool anyLoading: Object.keys(loadingMap).length > 0

    function openRestic(repoId_, snap) {
        mode = "restic"; repoId = repoId_; btrfsPlanId = ""
        snapshotId = snap.snapshot_id; snapshotLabel = snap.short_id
        selectedPaths = []; lastAnchorIndex = -1; errorText = ""; restoring = false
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
        selectedPaths = []; lastAnchorIndex = -1; errorText = ""; restoring = false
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
        lastAnchorIndex = -1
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

    // ---- Recursive & range selection helpers ----
    function isAncestor(anc, p) {
        if (anc === "/") return p !== "/"
        return p.startsWith(anc + "/")
    }

    // True if `path` itself OR any ancestor folder is selected.
    function isEffectivelySelected(path) {
        for (const p of selectedPaths) {
            if (p === path || isAncestor(p, path)) return true
        }
        return false
    }

    // True if `path` is not itself selected, but has at least one selected descendant.
    function isPartialSelected(path) {
        if (isEffectivelySelected(path)) return false
        for (const p of selectedPaths) {
            if (isAncestor(path, p)) return true
        }
        return false
    }

    // Add `path` and remove any redundant descendants already covered by it.
    function addSelectionTo(list, path) {
        for (const p of list) {
            if (p === path || isAncestor(p, path)) return list
        }
        const out = list.filter(p => !isAncestor(path, p))
        out.push(path)
        return out
    }

    // Remove `path` (and all descendants under it). If `path` was covered by an
    // ancestor folder, split the ancestor into its loaded sibling paths minus `path`.
    function removeSelectionFrom(list, path) {
        const directOrUnder = list.filter(p => p !== path && !isAncestor(path, p))
        // Check if an ancestor in `directOrUnder` still covers `path`
        const anc = directOrUnder.find(p => isAncestor(p, path))
        if (!anc) return directOrUnder

        let out = directOrUnder.filter(p => p !== anc)
        // Walk down from `anc` to `path`, adding sibling items along the chain
        let cur = anc
        const relParts = (anc === "/" ? path.slice(1) : path.slice(anc.length + 1)).split("/").filter(s => s.length > 0)
        for (const seg of relParts) {
            const nextCur = cur === "/" ? ("/" + seg) : (cur + "/" + seg)
            const kids = childrenMap[cur] || []
            for (const k of kids) {
                if (k.path !== nextCur) out = addSelectionTo(out, k.path)
            }
            cur = nextCur
        }
        return out
    }

    function selectRange(fromIdx, toIdx) {
        const lo = Math.max(0, Math.min(fromIdx, toIdx))
        const hi = Math.min(flatRows.length - 1, Math.max(fromIdx, toIdx))
        let next = selectedPaths.slice()
        for (let i = lo; i <= hi; i++) {
            const row = flatRows[i]
            if (row && row.rowType === "node") {
                next = addSelectionTo(next, row.path)
            }
        }
        selectedPaths = next
    }

    function handleSelectClick(index, path, shiftHeld) {
        if (shiftHeld && lastAnchorIndex >= 0 && lastAnchorIndex < flatRows.length) {
            selectRange(lastAnchorIndex, index)
            return
        }
        lastAnchorIndex = index
        if (isEffectivelySelected(path)) {
            selectedPaths = removeSelectionFrom(selectedPaths, path)
        } else {
            selectedPaths = addSelectionTo(selectedPaths, path)
        }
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

        // Top controls: filter + Open in Files + Collapse All + loading + selection count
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
                onClicked: { sh.selectedPaths = []; sh.lastAnchorIndex = -1 }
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
                    id: rowItem
                    required property var modelData
                    required property int index
                    readonly property bool isNode: modelData.rowType === "node"
                    readonly property bool isDir: isNode && modelData.kind === "dir"
                    readonly property bool isSel: isNode && sh.selectedPaths.length >= 0 && sh.isEffectivelySelected(modelData.path)
                    readonly property bool isPart: isNode && sh.selectedPaths.length >= 0 && sh.isPartialSelected(modelData.path)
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
                        x: 42 + (modelData.depth || 0) * 18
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
                        anchors.fill: parent; anchors.leftMargin: 6; anchors.rightMargin: 10; spacing: 4

                        // Tri-state checkbox (supports Shift+click range selection)
                        Item {
                            implicitWidth: 22; implicitHeight: 24
                            Rectangle {
                                anchors.centerIn: parent
                                width: 16; height: 16; radius: 4
                                color: (rowItem.isSel || rowItem.isPart) ? Theme.accent : Theme.window
                                border.width: (rowItem.isSel || rowItem.isPart) ? 0 : 1
                                border.color: Theme.separator
                                GLabel {
                                    anchors.centerIn: parent
                                    text: rowItem.isSel ? "✓" : rowItem.isPart ? "−" : ""
                                    color: "white"
                                    font.pixelSize: 12
                                    font.bold: true
                                }
                            }
                            MouseArea {
                                id: chkMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: mouse => sh.handleSelectClick(rowItem.index, modelData.path, (mouse.modifiers & Qt.ShiftModifier) !== 0)
                            }
                            GTip {
                                visible: chkMa.containsMouse
                                text: rowItem.isDir ? "Select this folder and everything inside it (Shift+click for range)" : "Select this file (Shift+click for range)"
                            }
                        }

                        // Indentation spacer
                        Item { implicitWidth: (modelData.depth || 0) * 18; implicitHeight: 1 }

                        // Disclosure chevron (▸ / ▾) for expanding/collapsing folders
                        Item {
                            implicitWidth: 22; implicitHeight: 26
                            Rectangle {
                                visible: rowItem.isDir && chevMa.containsMouse
                                anchors.centerIn: parent; width: 20; height: 20; radius: 4
                                color: Theme.hover
                            }
                            GLabel {
                                visible: rowItem.isDir
                                anchors.centerIn: parent
                                font.pixelSize: Theme.body
                                color: Theme.fgSecondary
                                text: modelData.loading ? "…" : (modelData.expanded ? "▾" : "▸")
                            }
                            MouseArea {
                                id: chevMa
                                visible: rowItem.isDir
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: sh.toggleExpand(modelData.path)
                            }
                            GTip { visible: rowItem.isDir && chevMa.containsMouse; text: modelData.expanded ? "Collapse folder" : "Expand folder" }
                        }

                        // Clickable label / metadata area: single-click selects (Shift+click range), double-click expands folder
                        Item {
                            Layout.fillWidth: true
                            implicitHeight: 28
                            RowLayout {
                                anchors.fill: parent; spacing: 6
                                GIcon {
                                    name: Theme.glyph(rowItem.isDir ? "folder" : "text-x-generic|document-new")
                                    size: 15
                                    tint: rowItem.isDir ? Theme.accent : Theme.fgSecondary
                                }
                                GLabel {
                                    id: nodeNameLbl
                                    Layout.fillWidth: true
                                    text: isNode ? (modelData.name + (rowItem.isDir && modelData.depth > 0 ? "/" : "")) : ""
                                    font.weight: rowItem.isDir && (modelData.depth || 0) === 0 ? Font.DemiBold : Font.Normal
                                    GTip { text: nodeNameLbl.text; visible: nma.containsMouse && nodeNameLbl.truncated }
                                }
                                GLabel {
                                    font.pixelSize: Theme.small; color: Theme.fgSecondary
                                    text: isNode && !rowItem.isDir ? Theme.fmtBytes(modelData.size) : ""
                                }
                                GLabel {
                                    font.pixelSize: Theme.small; color: Theme.fgTertiary
                                    text: isNode ? Theme.fmtDateTime(modelData.mtime) : ""
                                }
                            }
                            MouseArea {
                                id: nma
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: mouse => sh.handleSelectClick(rowItem.index, modelData.path, (mouse.modifiers & Qt.ShiftModifier) !== 0)
                                onDoubleClicked: { if (rowItem.isDir) sh.toggleExpand(modelData.path) }
                            }
                        }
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
                Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                font.pixelSize: Theme.small; color: Theme.fgSecondary
                text: sh.selectedPaths.length > 0
                    ? ("Will restore " + sh.selectedPaths.length + " selected item(s) including any selected folder contents" + (sh.mode === "btrfs" ? " (instant CoW reflink)" : ""))
                    : ("Click files/folders to select (Shift+click for ranges, ▸ to expand) — or restore all")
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
