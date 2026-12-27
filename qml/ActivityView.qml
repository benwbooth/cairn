import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Full searchable & filterable operation history log (backups, restores, prunes, checks, commands).
Item {
    id: av
    property var win
    property int filterIdx: 0 // 0 all, 1 backup, 2 restore, 3 maintenance, 4 errors

    readonly property var filtered: {
        const q = searchBox.text.trim().toLowerCase()
        return (win.operations || []).filter(op => {
            if (filterIdx === 1 && op.kind !== "backup") return false
            if (filterIdx === 2 && op.kind !== "restore") return false
            if (filterIdx === 3 && ["forget", "prune", "check", "unlock", "init", "custom"].indexOf(op.kind) < 0) return false
            if (filterIdx === 4 && op.status !== "error" && op.status !== "warning") return false
            if (!q) return true
            const hay = (op.kind + " " + op.status + " " + op.repo_id + " " + (op.plan_id || "") + " " + (op.error_message || "") + " " + (op.snapshot_id || "")).toLowerCase()
            return hay.indexOf(q) >= 0
        })
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        anchors.topMargin: 18
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            GLabel {
                Layout.fillWidth: true
                text: "Activity"
                font.pixelSize: Theme.large
                font.weight: Font.DemiBold
            }
            GField {
                id: searchBox
                implicitWidth: 200
                placeholderText: "Filter history…"
            }
            Segmented {
                current: av.filterIdx
                model: [
                    { text: "All", tip: "Every operation" },
                    { text: "Backups", tip: "Backup plan runs" },
                    { text: "Restores", tip: "File restores" },
                    { text: "Maintenance", tip: "Forget, prune, check, unlock, console" },
                    { text: "Issues", tip: "Errors and warnings" }
                ]
                onPicked: i => av.filterIdx = i
            }
            PushButton {
                visible: av.win.operations.some(o => o.status === "error" || o.status === "warning" || o.status === "cancelled")
                text: "Clear Errors"
                tip: "Remove all failed, warning, and cancelled entries from activity history"
                onClicked: av.win.clearErrors()
            }
            GButton {
                visible: av.win.operations.length > 0
                iconName: "edit-clear-history|edit-delete|user-trash"
                tip: "Clear all finished activity history"
                onClicked: av.win.confirmSheet(
                    "Clear activity history?",
                    "Removes all completed and failed operation logs from Cairn's history. Your backups and snapshots are untouched.",
                    "Clear History",
                    () => av.win.clearHistory()
                )
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.glassRadius
            color: Theme.field
            border.color: Theme.separator
            clip: true

            GLabel {
                anchors.centerIn: parent
                visible: av.filtered.length === 0
                color: Theme.fgSecondary
                text: "No matching operations."
            }

            ListView {
                id: lv
                anchors.fill: parent
                anchors.margins: 4
                model: av.filtered
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: GScrollBar {}
                KineticWheel { flickable: lv }
                delegate: Item {
                    required property var modelData
                    required property int index
                    width: lv.width
                    height: 50
                    Rectangle { visible: index > 0; x: 10; width: parent.width - 20; height: 1; color: Theme.separator }
                    Rectangle { anchors.fill: parent; anchors.margins: 2; radius: Theme.radius; color: oma.containsMouse ? Theme.hover : "transparent" }
                    MouseArea {
                        id: oma
                        anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                        onClicked: av.win.openOpLog(modelData)
                    }
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12; spacing: 10
                        Rectangle { width: 9; height: 9; radius: 4.5; color: Theme.statusColor(modelData.status) }
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 1
                            RowLayout {
                                spacing: 8
                                GLabel {
                                    font.weight: Font.DemiBold
                                    text: modelData.kind.charAt(0).toUpperCase() + modelData.kind.slice(1) + "  ·  " + (modelData.plan_id ? av.win.planName(modelData.plan_id) : av.win.repoName(modelData.repo_id))
                                }
                                Rectangle {
                                    implicitHeight: 18; implicitWidth: trigLbl.implicitWidth + 12; radius: 9
                                    color: Theme.window; border.color: Theme.separator
                                    GLabel { id: trigLbl; anchors.centerIn: parent; font.pixelSize: Theme.caption; color: Theme.fgSecondary; text: modelData.trigger }
                                }
                            }
                            GLabel {
                                Layout.fillWidth: true; font.pixelSize: Theme.small
                                color: modelData.status === "error" ? Theme.danger : Theme.fgSecondary
                                text: modelData.error_message
                                    ? modelData.error_message
                                    : modelData.kind === "backup"
                                      ? (modelData.files_new + " new, " + modelData.files_changed + " changed  ·  +" + Theme.fmtBytes(modelData.bytes_added) + (modelData.snapshot_id ? "  ·  " + modelData.snapshot_id.slice(0, 8) : ""))
                                      : (modelData.snapshot_id ? "Snapshot " + modelData.snapshot_id.slice(0, 8) : "Completed (" + modelData.status + ")")
                            }
                        }
                        GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: Theme.fmtDuration(modelData.started_at, modelData.finished_at) }
                        GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: Theme.fmtDateTime(modelData.started_at) }
                        GButton {
                            visible: modelData.status !== "running"
                            iconName: "window-close|edit-delete"
                            iconSize: 13
                            tip: "Dismiss this entry from history"
                            onClicked: av.win.deleteOperation(modelData.id)
                        }
                    }
                }
            }
        }
    }
}
