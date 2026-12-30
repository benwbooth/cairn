import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Backrest-style Backup Plan detail view: actions, live progress, schedule & retention cards,
// snapshots browser/restore, and plan operation history.
Item {
    id: pv
    property var win
    property int tab: 0 // 0 snapshots, 1 history

    readonly property var entry: win.planEntry(win.selectedId)
    readonly property var plan: entry ? entry.plan : null
    readonly property var liveOp: plan ? win.liveForPlan(plan.id) : null
    readonly property var planSnaps: {
        if (!plan) return []
        const r = win.repoEntry(plan.repo_id)
        if (!r || !r.snapshots) return []
        return r.snapshots.filter(s => s.plan_id === plan.id || (s.tags || []).indexOf("cairn:plan:" + plan.id) >= 0)
    }
    readonly property var planOps: plan ? win.operations.filter(o => o.plan_id === plan.id) : []

    Flickable {
        id: flick
        anchors.fill: parent
        visible: pv.plan !== null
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
                    GLabel {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        elide: Text.ElideNone
                        text: pv.plan ? pv.plan.name : ""
                        font.pixelSize: Theme.large
                        font.weight: Font.DemiBold
                    }
                    GLabel {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        elide: Text.ElideNone
                        color: Theme.fgSecondary
                        font.pixelSize: Theme.small
                        text: pv.plan ? ("Destination: " + pv.win.repoName(pv.plan.repo_id) + "  ·  " + (pv.entry.schedule_summary || "Manual")) : ""
                    }
                }
                RowLayout {
                    Layout.fillWidth: false
                    Layout.alignment: body.width < 680 ? Qt.AlignLeft : (Qt.AlignRight | Qt.AlignVCenter)
                    spacing: 8
                    PushButton {
                        visible: !pv.liveOp
                        text: "Back Up Now"
                        primary: true
                        tip: Help.tip("Run this backup plan immediately", "backupnow")
                        onClicked: pv.win.runPlanNow(pv.plan.id, false)
                    }
                    PushButton {
                        visible: !!pv.liveOp
                        text: "Cancel"
                        destructive: true
                        tip: "Stop the running backup"
                        onClicked: pv.win.cancelOp(pv.liveOp.op_id)
                    }
                    PushButton {
                        text: "Dry Run"
                        enabled: !pv.liveOp
                        tip: "Simulate a backup without writing to the repository"
                        onClicked: pv.win.runPlanNow(pv.plan.id, true)
                    }
                    PushButton {
                        text: "Edit…"
                        tip: "Edit folders, exclusions, systemd schedule, retention, and hooks"
                        onClicked: pv.win.openEditPlan(pv.plan)
                    }
                    PushButton {
                        text: "Delete"
                        destructive: true
                        tip: "Delete this backup plan (existing snapshots stay in the repository)"
                        onClicked: pv.win.confirmSheet(
                            "Delete backup plan “" + pv.plan.name + "”?",
                            "This removes the plan and its systemd timer. Existing snapshots in the repository are kept.",
                            "Delete Plan",
                            () => pv.win.deletePlan(pv.plan.id)
                        )
                    }
                }
            }

            // Live progress banner
            Rectangle {
                visible: !!pv.liveOp
                Layout.fillWidth: true
                implicitHeight: liveCol.implicitHeight + 20
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.accent
                ColumnLayout {
                    id: liveCol
                    anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 10; spacing: 6
                    RowLayout {
                        Layout.fillWidth: true
                        BusyDots { running: true }
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.weight: Font.DemiBold; text: pv.liveOp ? (pv.liveOp.phase + "  " + Math.round((pv.liveOp.percent_done || 0) * 100) + "%") : "" }
                        GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: pv.liveOp ? (Theme.fmtBytes(pv.liveOp.bytes_done) + " / " + Theme.fmtBytes(pv.liveOp.total_bytes)) : "" }
                    }
                    Rectangle {
                        Layout.fillWidth: true; height: 6; radius: 3; color: Theme.separator
                        Rectangle {
                            height: parent.height; radius: 3; color: Theme.accent
                            width: Math.max(6, parent.width * Math.min(1, Math.max(0, pv.liveOp ? (pv.liveOp.percent_done || 0) : 0)))
                        }
                    }
                    GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary; text: pv.liveOp ? pv.liveOp.current_file : "" }
                }
            }

            // Plan info cards
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.preferredWidth: 1
                    implicitHeight: Math.max(88, schedCol.implicitHeight + 24)
                    radius: Theme.glassRadius; color: Theme.field; border.color: Theme.separator
                    ColumnLayout {
                        id: schedCol
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 12; spacing: 3
                        GLabel { Layout.fillWidth: true; Layout.minimumHeight: Theme.controlHeight; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Schedule (systemd timer)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: pv.entry ? pv.entry.schedule_summary : ""; font.weight: Font.DemiBold }
                        GLabel {
                            Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                            font.pixelSize: Theme.small; color: Theme.fgSecondary
                            text: (pv.entry && pv.entry.timer && pv.entry.timer.next_run) ? ("Next run: " + pv.entry.timer.next_run) : "Timer not scheduled"
                        }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.preferredWidth: 1
                    implicitHeight: Math.max(88, retCol.implicitHeight + 24)
                    radius: Theme.glassRadius; color: Theme.field; border.color: Theme.separator
                    ColumnLayout {
                        id: retCol
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 12; spacing: 3
                        RowLayout {
                            Layout.fillWidth: true; spacing: 8
                            GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Retention Policy"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                            GButton {
                                text: "Apply Now"
                                tip: "Run restic forget for this plan's retention policy now"
                                onClicked: pv.win.forgetPlanNow(pv.plan.id)
                            }
                        }
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: pv.entry ? pv.entry.retention_summary : ""; font.weight: Font.DemiBold }
                        GLabel {
                            Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                            font.pixelSize: Theme.small; color: Theme.fgSecondary
                            text: pv.plan && pv.plan.retention.prune_after_forget ? "Prunes unused data after forget" : "Marks snapshots forgotten (prune runs on repo schedule)"
                        }
                    }
                }
            }

            // Paths & Exclusions card
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: pathsCol.implicitHeight + 24
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                ColumnLayout {
                    id: pathsCol
                    anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 12; spacing: 6
                    GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Folders Backed Up"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    Flow {
                        id: pathsFlow
                        Layout.fillWidth: true; Layout.preferredWidth: 1; spacing: 6
                        Repeater {
                            model: pv.plan ? pv.plan.paths : []
                            Rectangle {
                                required property string modelData
                                height: 24; width: Math.min(pl.implicitWidth + 16, pathsFlow.width); radius: 12
                                color: Theme.window; border.color: Theme.separator
                                GLabel {
                                    id: pl; anchors.centerIn: parent
                                    width: Math.min(implicitWidth, pathsFlow.width - 16)
                                    text: modelData; font.pixelSize: Theme.small; font.family: Theme.mono
                                    elide: Text.ElideMiddle
                                    GTip { text: modelData; visible: plHover.hovered && pl.truncated }
                                    HoverHandler { id: plHover }
                                }
                            }
                        }
                    }
                    GLabel {
                        visible: pv.plan && pv.plan.excludes.length > 0
                        Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                        text: "Exclusions (" + (pv.plan ? pv.plan.excludes.length : 0) + ")" + (pv.plan && pv.plan.exclude_caches ? "  ·  skipping CACHEDIR.TAG folders" : "")
                        font.pixelSize: Theme.small; color: Theme.fgSecondary
                    }
                    GLabel {
                        visible: pv.plan && pv.plan.excludes.length > 0
                        Layout.fillWidth: true
                        font.pixelSize: Theme.caption; font.family: Theme.mono; color: Theme.fgTertiary
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        text: pv.plan ? pv.plan.excludes.join("   ") : ""
                    }
                }
            }

            // Tab switcher: Snapshots | History
            RowLayout {
                Layout.fillWidth: true
                Segmented {
                    current: pv.tab
                    model: [
                        { text: "Snapshots (" + pv.planSnaps.length + ")", tip: "Snapshots created by this backup plan" },
                        { text: "History (" + pv.planOps.length + ")", tip: "Recent runs of this plan" }
                    ]
                    onPicked: i => pv.tab = i
                }
                Item { Layout.fillWidth: true }
                GButton {
                    text: "Refresh Snapshots"
                    iconName: "view-refresh"
                    tip: "Query restic for the latest snapshot list"
                    onClicked: pv.win.refreshRepoSnapshots(pv.plan.repo_id)
                }
            }

            // Snapshots list
            Rectangle {
                visible: pv.tab === 0
                Layout.fillWidth: true
                implicitHeight: snapCol.implicitHeight + 8
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                Column {
                    id: snapCol
                    anchors.left: parent.left; anchors.right: parent.right; y: 4
                    GLabel {
                        visible: pv.planSnaps.length === 0
                        width: parent.width
                        leftPadding: 14; rightPadding: 14; topPadding: 16; bottomPadding: 16
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        color: Theme.fgSecondary
                        text: "No snapshots yet for this plan. Click Back Up Now to create the first one."
                    }
                    Repeater {
                        model: pv.planSnaps
                        Item {
                            required property var modelData
                            required property int index
                            width: parent.width; height: Math.max(52, snapRow.implicitHeight + 16)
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
                                    GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: Theme.fmtDateTime(modelData.time) + "  (" + Theme.fmtRelTime(modelData.time) + ")"; font.weight: Font.DemiBold }
                                    GLabel {
                                        Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary
                                        text: (modelData.hostname || "") + (modelData.total_files ? ("  ·  " + modelData.total_files + " files  ·  " + Theme.fmtBytes(modelData.total_bytes)) : "")
                                    }
                                }
                                PushButton {
                                    text: "Browse & Restore…"
                                    tip: "Explore files in this snapshot and restore selected items or everything"
                                    onClicked: pv.win.openSnapshotBrowser(pv.plan.repo_id, modelData)
                                }
                                GButton {
                                    iconName: "edit-delete|user-trash"
                                    tip: "Forget (remove) this snapshot"
                                    onClicked: pv.win.confirmSheet(
                                        "Forget snapshot " + modelData.short_id + "?",
                                        "This removes the snapshot from restic's index. Run Prune to reclaim disk space.",
                                        "Forget Snapshot",
                                        () => pv.win.forgetSnapshot(pv.plan.repo_id, modelData.snapshot_id, false)
                                    )
                                }
                            }
                        }
                    }
                }
            }

            // Plan History list
            Rectangle {
                visible: pv.tab === 1
                Layout.fillWidth: true
                implicitHeight: histCol.implicitHeight + 8
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                Column {
                    id: histCol
                    anchors.left: parent.left; anchors.right: parent.right; y: 4
                    GLabel {
                        visible: pv.planOps.length === 0
                        width: parent.width
                        leftPadding: 14; rightPadding: 14; topPadding: 14; bottomPadding: 14
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        color: Theme.fgSecondary; text: "No runs recorded for this plan yet."
                    }
                    Repeater {
                        model: pv.planOps
                        Item {
                            required property var modelData
                            required property int index
                            width: parent.width; height: Math.max(44, histRow.implicitHeight + 16)
                            Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                            Rectangle { anchors.fill: parent; anchors.margins: 3; radius: Theme.radius; color: hma.containsMouse ? Theme.hover : "transparent" }
                            MouseArea { id: hma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: pv.win.openOpLog(modelData) }
                            RowLayout {
                                id: histRow
                                anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: 14; anchors.rightMargin: 14; spacing: 10
                                Rectangle { width: 8; height: 8; radius: 4; color: Theme.statusColor(modelData.status) }
                                GLabel { Layout.preferredWidth: 66; font.weight: Font.DemiBold; font.pixelSize: Theme.small; text: modelData.kind }
                                GLabel {
                                    Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                                    text: modelData.error_message ? modelData.error_message
                                        : (modelData.files_new + " new, " + modelData.files_changed + " changed  ·  +" + Theme.fmtBytes(modelData.bytes_added))
                                    color: modelData.status === "error" ? Theme.danger : Theme.fg
                                }
                                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: Theme.fmtDuration(modelData.started_at, modelData.finished_at) }
                                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: Theme.fmtDateTime(modelData.started_at) }
                            }
                        }
                    }
                }
            }
        }
    }
}
