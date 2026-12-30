import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Dashboard view: active live jobs, health summary cards, quick plan triggers, and recent activity.
Item {
    id: ov
    property var win

    EmptyState {
        anchors.fill: parent
        visible: ov.win.repos.length === 0
        win: ov.win
    }

    Flickable {
        id: flick
        anchors.fill: parent
        visible: ov.win.repos.length > 0
        contentWidth: width
        contentHeight: body.implicitHeight + 36
        clip: true
        ScrollBar.vertical: GScrollBar {}
        KineticWheel { flickable: flick }

        ColumnLayout {
            id: body
            x: 24; y: 18
            width: Math.max(320, flick.width - 48)
            spacing: 18

            // Header
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    GLabel {
                        text: "Overview"
                        font.pixelSize: Theme.large
                        font.weight: Font.DemiBold
                    }
                    GLabel {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        elide: Text.ElideNone
                        color: Theme.fgSecondary
                        font.pixelSize: Theme.small
                        text: {
                            const r = ov.win.repos.length
                            const p = ov.win.plans.length
                            const t = ov.win.activeTimerCount
                            return r + " repositor" + (r === 1 ? "y" : "ies") + "  ·  " + p + " plan" + (p === 1 ? "" : "s") + "  ·  " + t + " scheduled timer" + (t === 1 ? "" : "s")
                        }
                    }
                }
                PushButton {
                    text: "Add Repository…"
                    tip: Help.tip("Connect a Hearth Cloud Drive (rclone), local disk, or remote server", "newrepo")
                    onClicked: ov.win.openNewRepo()
                }
                PushButton {
                    text: "New Plan…"
                    primary: true
                    tip: Help.tip("Create a scheduled backup plan", "newplan")
                    onClicked: ov.win.openNewPlan()
                }
            }

            // Warning banner if restic is missing
            Rectangle {
                visible: ov.win.status.restic_available === false
                Layout.fillWidth: true
                implicitHeight: warnLbl.implicitHeight + 20
                radius: Theme.radius
                color: Qt.rgba(Theme.danger.r, Theme.danger.g, Theme.danger.b, 0.14)
                border.color: Qt.rgba(Theme.danger.r, Theme.danger.g, Theme.danger.b, 0.45)
                GLabel {
                    id: warnLbl
                    anchors.fill: parent
                    anchors.margins: 10
                    wrapMode: Text.WordWrap
                    elide: Text.ElideNone
                    color: Theme.danger
                    text: "restic was not found on PATH. Install restic or configure its path in Settings."
                }
            }

            // Active live operations (from GUI, CLI, or systemd timers!)
            ColumnLayout {
                visible: ov.win.liveOps.length > 0
                Layout.fillWidth: true
                spacing: 8
                GLabel {
                    text: "Running Now"
                    font.pixelSize: Theme.small
                    font.weight: Font.DemiBold
                    color: Theme.fgSecondary
                }
                Repeater {
                    model: ov.win.liveOps
                    Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: liveCol.implicitHeight + 24
                        radius: Theme.glassRadius
                        color: Theme.field
                        border.color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.45)

                        ColumnLayout {
                            id: liveCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 12
                            spacing: 8
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                BusyDots { running: true }
                                GLabel {
                                    Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                                    font.weight: Font.DemiBold
                                    text: (modelData.kind || "backup").toUpperCase() + "  ·  " + (modelData.plan_id || modelData.repo_id) + (modelData.trigger === "scheduled" ? " (scheduled)" : "")
                                }
                                GLabel {
                                    color: Theme.fgSecondary
                                    font.pixelSize: Theme.small
                                    text: Math.round((modelData.percent_done || 0) * 100) + "%"
                                }
                                PushButton {
                                    text: "Cancel"
                                    destructive: true
                                    tip: "Stop this running operation"
                                    onClicked: ov.win.cancelOp(modelData.op_id)
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                height: 6; radius: 3
                                color: Theme.separator
                                Rectangle {
                                    height: parent.height; radius: 3
                                    width: Math.max(6, parent.width * Math.min(1, Math.max(0, modelData.percent_done || 0)))
                                    color: Theme.accent
                                    Behavior on width { enabled: !Theme.reduceMotion; NumberAnimation { duration: 180 } }
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                GLabel {
                                    Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                                    font.pixelSize: Theme.small
                                    color: Theme.fgSecondary
                                    text: modelData.current_file || modelData.phase || "Working…"
                                }
                                GLabel {
                                    font.pixelSize: Theme.small
                                    color: Theme.fgSecondary
                                    text: (modelData.files_done || 0) + " / " + (modelData.total_files || 0) + " files  ·  " + Theme.fmtBytes(modelData.bytes_done || 0)
                                }
                            }
                        }
                    }
                }
            }

            // Summary metric cards
            GridLayout {
                Layout.fillWidth: true
                columns: body.width < 620 ? 2 : 4
                columnSpacing: 12
                rowSpacing: 12
                Repeater {
                    model: [
                        { label: "Total Stored", value: Theme.fmtBytes(ov.win.totalStoredBytes), sub: ov.win.totalSnapshots + " snapshots" },
                        { label: "Backup Plans", value: String(ov.win.plans.length), sub: ov.win.activeTimerCount + " scheduled" },
                        { label: "Repositories", value: String(ov.win.repos.length), sub: (((ov.win.status.hearth_accounts || {}).google_accounts || []).length + ((ov.win.status.rclone || {}).remotes || []).length) + " cloud drives" },
                        { label: "Status", value: ov.win.recentErrorCount === 0 ? "Healthy" : ov.win.recentErrorCount + " Issue" + (ov.win.recentErrorCount === 1 ? "" : "s"), sub: ov.win.recentErrorCount === 0 ? "All recent backups OK" : "Check Activity log", good: ov.win.recentErrorCount === 0 }
                    ]
                    Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 1
                        implicitHeight: Math.max(74, metricCol.implicitHeight + 24)
                        radius: Theme.glassRadius
                        color: Theme.field
                        border.color: Theme.separator
                        ColumnLayout {
                            id: metricCol
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.margins: 12
                            spacing: 2
                            GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: modelData.label; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                            GLabel {
                                Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                                text: modelData.value
                                font.pixelSize: Theme.title + 2
                                font.weight: Font.DemiBold
                                color: modelData.good === true ? Theme.good : modelData.good === false ? Theme.danger : Theme.fg
                            }
                            GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: modelData.sub; font.pixelSize: Theme.caption; color: Theme.fgTertiary }
                        }
                    }
                }
            }

            // Backup Plans section
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    GLabel { Layout.fillWidth: true; text: "Backup Plans"; font.pixelSize: Theme.title; font.weight: Font.DemiBold }
                    GButton {
                        text: "Sync Timers"
                        iconName: "view-refresh"
                        tip: Help.tip("Regenerate and enable systemd --user timers", "synctimers")
                        onClicked: ov.win.syncTimers()
                    }
                }
                Rectangle {
                    visible: ov.win.plans.length === 0
                    Layout.fillWidth: true
                    implicitHeight: Math.max(72, emptyPlansRow.implicitHeight + 28)
                    radius: Theme.glassRadius
                    color: Theme.field
                    border.color: Theme.separator
                    RowLayout {
                        id: emptyPlansRow
                        anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 14; spacing: 12
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; color: Theme.fgSecondary; text: "No backup plans yet. Create a plan to choose folders, exclusions, schedule, and retention." }
                        PushButton { text: "Create Plan…"; primary: true; onClicked: ov.win.openNewPlan() }
                    }
                }
                Repeater {
                    model: ov.win.plans
                    Rectangle {
                        id: card
                        required property var modelData
                        readonly property var p: modelData.plan
                        readonly property var last: modelData.last_backup
                        readonly property var tmr: modelData.timer
                        readonly property var liveOp: ov.win.liveForPlan(p.id)
                        Layout.fillWidth: true
                        implicitHeight: Math.max(68, planCardRow.implicitHeight + 24)
                        radius: Theme.glassRadius
                        color: maCard.containsMouse ? Theme.hover : Theme.field
                        border.color: Theme.separator

                        MouseArea {
                            id: maCard
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: ov.win.go("plan", p.id)
                        }
                        RowLayout {
                            id: planCardRow
                            anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                            anchors.leftMargin: 14; anchors.rightMargin: 14
                            spacing: 12
                            Rectangle {
                                width: 10; height: 10; radius: 5
                                color: card.liveOp ? Theme.accent : card.last ? Theme.statusColor(card.last.status) : Theme.fgTertiary
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8
                                    GLabel { text: p.name; font.weight: Font.DemiBold }
                                    GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "→ " + ov.win.repoName(p.repo_id); font.pixelSize: Theme.small; color: Theme.fgSecondary }
                                }
                                GLabel {
                                    Layout.fillWidth: true
                                    wrapMode: Text.Wrap; elide: Text.ElideNone
                                    font.pixelSize: Theme.small
                                    color: Theme.fgSecondary
                                    text: {
                                        const parts = [modelData.schedule_summary || "Manual"]
                                        if (card.last) parts.push("Last: " + Theme.fmtRelTime(card.last.started_at) + " (" + card.last.status + ")")
                                        else parts.push("Never backed up")
                                        if (card.tmr && card.tmr.next_run) parts.push("Next: " + card.tmr.next_run)
                                        return parts.join("  ·  ")
                                    }
                                }
                            }
                            PushButton {
                                visible: !card.liveOp
                                text: "Back Up Now"
                                tip: "Run this backup plan immediately"
                                onClicked: ov.win.runPlanNow(p.id, false)
                            }
                            PushButton {
                                visible: !!card.liveOp
                                text: "Cancel"
                                destructive: true
                                onClicked: ov.win.cancelOp(card.liveOp.op_id)
                            }
                        }
                    }
                }
            }

            // Recent Activity section
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    GLabel { Layout.fillWidth: true; text: "Recent Activity"; font.pixelSize: Theme.title; font.weight: Font.DemiBold }
                    GButton { text: "View All"; tip: "Open full operation history"; onClicked: ov.win.go("activity") }
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: recentCol.implicitHeight + 8
                    radius: Theme.glassRadius
                    color: Theme.field
                    border.color: Theme.separator
                    Column {
                        id: recentCol
                        anchors.left: parent.left; anchors.right: parent.right
                        y: 4
                        GLabel {
                            visible: ov.win.operations.length === 0
                            width: parent.width
                            leftPadding: 14; rightPadding: 14; topPadding: 14; bottomPadding: 14
                            wrapMode: Text.Wrap; elide: Text.ElideNone
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            color: Theme.fgSecondary
                            text: "No operations recorded yet."
                        }
                        Repeater {
                            model: ov.win.operations.slice(0, 6)
                            Item {
                                required property var modelData
                                required property int index
                                width: parent.width; height: Math.max(42, recRow.implicitHeight + 14)
                                Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                                Rectangle { anchors.fill: parent; anchors.margins: 3; radius: Theme.radius; color: rma.containsMouse ? Theme.hover : "transparent" }
                                MouseArea {
                                    id: rma
                                    anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: ov.win.openOpLog(modelData)
                                }
                                RowLayout {
                                    id: recRow
                                    anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: 14; anchors.rightMargin: 14; spacing: 10
                                    Rectangle { width: 8; height: 8; radius: 4; color: Theme.statusColor(modelData.status) }
                                    GLabel {
                                        Layout.preferredWidth: 72
                                        font.weight: Font.DemiBold
                                        font.pixelSize: Theme.small
                                        text: modelData.kind.charAt(0).toUpperCase() + modelData.kind.slice(1)
                                    }
                                    GLabel {
                                        Layout.fillWidth: true
                                        wrapMode: Text.Wrap; elide: Text.ElideNone
                                        text: (modelData.plan_id ? ov.win.planName(modelData.plan_id) : ov.win.repoName(modelData.repo_id)) +
                                              (modelData.error_message ? "  —  " + modelData.error_message : modelData.bytes_added > 0 ? "  ·  +" + Theme.fmtBytes(modelData.bytes_added) : "")
                                        color: modelData.status === "error" ? Theme.danger : Theme.fg
                                    }
                                    GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: Theme.fmtRelTime(modelData.started_at) }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
