import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Backrest-style Repository detail view: maintenance actions (Check, Prune, Stats,
// Unlock, Console), storage metrics, snapshot explorer, and repo history.
Item {
    id: rv
    property var win
    property int tab: 0 // 0 snapshots, 1 history

    readonly property var entry: win.repoEntry(win.selectedId)
    readonly property var repo: entry ? entry.repo : null
    readonly property var stats: entry ? entry.stats : null
    readonly property var snaps: entry ? (entry.snapshots || []) : []
    readonly property var repoOps: repo ? win.operations.filter(o => o.repo_id === repo.id) : []

    Flickable {
        id: flick
        anchors.fill: parent
        visible: rv.repo !== null
        contentWidth: width
        contentHeight: body.implicitHeight + 36
        clip: true
        ScrollBar.vertical: GScrollBar {}
        KineticWheel { flickable: flick }

        ColumnLayout {
            id: body
            x: 24; y: 18
            width: Math.max(320, flick.width - 48)
            spacing: 16

            // Header
            GridLayout {
                Layout.fillWidth: true
                columns: body.width < 680 ? 1 : 2
                columnSpacing: 8
                rowSpacing: 8
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    RowLayout {
                        Layout.fillWidth: true; spacing: 8
                        GLabel {
                            text: rv.repo ? rv.repo.name : ""
                            font.pixelSize: Theme.large
                            font.weight: Font.DemiBold
                        }
                        Rectangle {
                            implicitHeight: 22; implicitWidth: kLbl.implicitWidth + 14; radius: 11
                            color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.16)
                            GLabel {
                                id: kLbl; anchors.centerIn: parent
                                font.pixelSize: Theme.caption; font.weight: Font.DemiBold; color: Theme.accent
                                text: rv.repo ? (rv.repo.kind === "hearth_google" ? "Hearth Google Drive" : rv.repo.kind === "rclone" ? "Hearth rclone" : rv.repo.kind.toUpperCase()) : ""
                            }
                        }
                        Item { Layout.fillWidth: true }
                    }
                    GLabel {
                        Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                        font.pixelSize: Theme.small; font.family: Theme.mono; color: Theme.fgSecondary
                        text: rv.repo ? (rv.repo.kind === "hearth_google" ? ("Google Drive (" + rv.repo.hearth_email + "):" + (rv.repo.rclone_path || "")) : rv.repo.uri) : ""
                    }
                }
                RowLayout {
                    Layout.fillWidth: false
                    Layout.alignment: body.width < 680 ? Qt.AlignLeft : (Qt.AlignRight | Qt.AlignVCenter)
                    spacing: 8
                    PushButton {
                        text: "Refresh"
                        tip: "Fetch latest snapshots and stats from restic"
                        onClicked: rv.win.refreshRepoAll(rv.repo.id)
                    }
                    PushButton {
                        text: "Console…"
                        tip: "Run any raw restic command against this repository"
                        onClicked: rv.win.openConsole(rv.repo)
                    }
                    PushButton {
                        text: "Edit…"
                        tip: "Edit repository location, password, flags, and maintenance timers"
                        onClicked: rv.win.openEditRepo(rv.repo)
                    }
                    PushButton {
                        text: "Delete"
                        destructive: true
                        tip: "Remove repository from Cairn (remote backup files are NOT deleted)"
                        onClicked: rv.win.confirmSheet(
                            "Remove repository “" + rv.repo.name + "” from Cairn?",
                            "Only Cairn's local reference and saved password are removed. Your encrypted restic data stays untouched.",
                            "Remove Repository",
                            () => rv.win.deleteRepo(rv.repo.id)
                        )
                    }
                }
            }

            // Maintenance action bar
            Flow {
                Layout.fillWidth: true
                spacing: 8
                PushButton {
                    text: "Check Integrity"
                    tip: "Run restic check to verify repository structure and data"
                    onClicked: rv.win.repoOp("check_repo", { repo_id: rv.repo.id }, "Integrity check complete")
                }
                PushButton {
                    text: "Prune Unused Data"
                    tip: "Run restic prune to reclaim space from forgotten snapshots"
                    onClicked: rv.win.repoOp("prune_repo", { repo_id: rv.repo.id }, "Repository pruned")
                }
                PushButton {
                    text: "Recalculate Stats"
                    tip: "Query restic stats (raw-data & restore-size)"
                    onClicked: rv.win.repoOp("stats_repo", { repo_id: rv.repo.id }, "Repository stats updated")
                }
                PushButton {
                    text: "Unlock"
                    tip: "Remove stale locks left by interrupted backups"
                    onClicked: rv.win.repoOp("unlock_repo", { repo_id: rv.repo.id }, "Repository unlocked")
                }
                PushButton {
                    text: "New Plan for Repo…"
                    primary: true
                    tip: "Create a backup plan targeting this repository"
                    onClicked: rv.win.openNewPlan(rv.repo.id)
                }
            }

            // Metrics cards
            GridLayout {
                Layout.fillWidth: true
                columns: body.width < 620 ? 2 : 4
                columnSpacing: 12
                rowSpacing: 12
                Repeater {
                    model: [
                        { label: "Stored (Deduplicated)", value: rv.stats ? Theme.fmtBytes(rv.stats.total_size) : "—", sub: rv.stats ? ("Updated " + Theme.fmtRelTime(rv.stats.updated_at)) : "Click Recalculate Stats" },
                        { label: "Uncompressed Size", value: rv.stats && rv.stats.raw_size > 0 ? Theme.fmtBytes(rv.stats.raw_size) : "—", sub: rv.stats && rv.stats.raw_size > 0 && rv.stats.total_size > 0 ? ((rv.stats.raw_size / rv.stats.total_size).toFixed(1) + "× dedup / compress") : "Restore footprint" },
                        { label: "Snapshots", value: String(rv.snaps.length), sub: rv.stats ? (rv.stats.total_file_count + " total files") : "Cached snapshot count" },
                        { label: "Maintenance Timers", value: ((rv.repo && rv.repo.prune_policy.enabled) || (rv.repo && rv.repo.check_policy.enabled)) ? "Scheduled" : "Manual", sub: (rv.repo && rv.repo.prune_policy.enabled ? "Prune ON  " : "Prune off  ") + "·  " + (rv.repo && rv.repo.check_policy.enabled ? "Check ON" : "Check off") }
                    ]
                    Rectangle {
                        required property var modelData
                        Layout.fillWidth: true; Layout.fillHeight: true; Layout.preferredWidth: 1
                        implicitHeight: Math.max(74, metricCol.implicitHeight + 24)
                        radius: Theme.glassRadius; color: Theme.field; border.color: Theme.separator
                        ColumnLayout {
                            id: metricCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 12; spacing: 2
                            GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: modelData.label; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                            GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: modelData.value; font.pixelSize: Theme.title + 1; font.weight: Font.DemiBold }
                            GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: modelData.sub; font.pixelSize: Theme.caption; color: Theme.fgTertiary }
                        }
                    }
                }
            }

            // Tab switcher
            Segmented {
                current: rv.tab
                model: [
                    { text: "Snapshots (" + rv.snaps.length + ")", tip: "All snapshots stored in this repository" },
                    { text: "History (" + rv.repoOps.length + ")", tip: "Operations performed on this repository" }
                ]
                onPicked: i => rv.tab = i
            }

            // Snapshots list
            Rectangle {
                visible: rv.tab === 0
                Layout.fillWidth: true
                implicitHeight: snapCol.implicitHeight + 8
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                Column {
                    id: snapCol
                    anchors.left: parent.left; anchors.right: parent.right; y: 4
                    GLabel {
                        visible: rv.snaps.length === 0
                        width: parent.width
                        leftPadding: 14; rightPadding: 14; topPadding: 16; bottomPadding: 16
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        color: Theme.fgSecondary
                        text: "No cached snapshots yet. Click Refresh or run a backup plan."
                    }
                    Repeater {
                        model: rv.snaps
                        Item {
                            required property var modelData
                            required property int index
                            width: parent.width; height: Math.max(56, snapRow.implicitHeight + 16)
                            Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                            RowLayout {
                                id: snapRow
                                anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: 14; anchors.rightMargin: 14; spacing: 10
                                Rectangle {
                                    implicitHeight: 22; implicitWidth: sid.implicitWidth + 14; radius: 5
                                    color: Theme.window; border.color: Theme.separator
                                    GLabel { id: sid; anchors.centerIn: parent; text: modelData.short_id; font.family: Theme.mono; font.pixelSize: Theme.small }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 1
                                    GridLayout {
                                        Layout.fillWidth: true
                                        columns: body.width < 680 ? 1 : 2
                                        columnSpacing: 8; rowSpacing: 1
                                        GLabel { Layout.fillWidth: body.width < 680; wrapMode: Text.Wrap; elide: Text.ElideNone; text: Theme.fmtDateTime(modelData.time) + "  (" + Theme.fmtRelTime(modelData.time) + ")"; font.weight: Font.DemiBold }
                                        GLabel {
                                            visible: !!modelData.plan_id
                                            Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                                            font.pixelSize: Theme.small; color: Theme.accent
                                            text: modelData.plan_id ? rv.win.planName(modelData.plan_id) : ""
                                        }
                                    }
                                    GLabel {
                                        Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary
                                        text: (modelData.paths || []).join(", ")
                                    }
                                }
                                PushButton {
                                    text: "Browse & Restore…"
                                    tip: "Inspect files and restore from this snapshot"
                                    onClicked: rv.win.openSnapshotBrowser(rv.repo.id, modelData)
                                }
                                GButton {
                                    iconName: "edit-delete|user-trash"
                                    tip: "Forget this snapshot"
                                    onClicked: rv.win.confirmSheet(
                                        "Forget snapshot " + modelData.short_id + "?",
                                        "Removes this snapshot from restic. Run Prune afterwards to free space.",
                                        "Forget",
                                        () => rv.win.forgetSnapshot(rv.repo.id, modelData.snapshot_id, false)
                                    )
                                }
                            }
                        }
                    }
                }
            }

            // Repo operations history
            Rectangle {
                visible: rv.tab === 1
                Layout.fillWidth: true
                implicitHeight: histCol.implicitHeight + 8
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                Column {
                    id: histCol
                    anchors.left: parent.left; anchors.right: parent.right; y: 4
                    GLabel {
                        visible: rv.repoOps.length === 0
                        width: parent.width
                        leftPadding: 14; rightPadding: 14; topPadding: 14; bottomPadding: 14
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        color: Theme.fgSecondary; text: "No operations recorded for this repository yet."
                    }
                    Repeater {
                        model: rv.repoOps
                        Item {
                            required property var modelData
                            required property int index
                            width: parent.width; height: Math.max(44, histRow.implicitHeight + 16)
                            Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                            Rectangle { anchors.fill: parent; anchors.margins: 3; radius: Theme.radius; color: rma.containsMouse ? Theme.hover : "transparent" }
                            MouseArea { id: rma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: rv.win.openOpLog(modelData) }
                            RowLayout {
                                id: histRow
                                anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: 14; anchors.rightMargin: 14; spacing: 10
                                Rectangle { width: 8; height: 8; radius: 4; color: Theme.statusColor(modelData.status) }
                                GLabel { Layout.preferredWidth: 68; font.weight: Font.DemiBold; font.pixelSize: Theme.small; text: modelData.kind }
                                GLabel {
                                    Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                                    color: modelData.status === "error" ? Theme.danger : Theme.fg
                                    text: modelData.error_message || (modelData.plan_id ? rv.win.planName(modelData.plan_id) : rv.repo.name) + (modelData.bytes_added > 0 ? "  ·  +" + Theme.fmtBytes(modelData.bytes_added) : "")
                                }
                                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: Theme.fmtDateTime(modelData.started_at) }
                            }
                        }
                    }
                }
            }
        }
    }
}
