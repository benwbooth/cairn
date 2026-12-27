import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Btrfs local snapshot plan view: instant snapshot trigger, retention pruning,
// schedule card, and snapshot table with Browse & Restore, Open in Grove, and Delete.
Item {
    id: bv
    property var win

    readonly property var entry: win.btrfsEntry(win.selectedId)
    readonly property var plan: entry ? entry.plan : null
    readonly property var snaps: entry ? (entry.snapshots || []) : []

    Flickable {
        id: flick
        anchors.fill: parent
        visible: bv.plan !== null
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
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 2
                    RowLayout {
                        spacing: 8
                        GLabel { text: bv.plan ? bv.plan.name : ""; font.pixelSize: Theme.large; font.weight: Font.DemiBold }
                        Rectangle {
                            implicitHeight: 22; implicitWidth: bTag.implicitWidth + 14; radius: 11
                            color: Qt.rgba(Theme.good.r, Theme.good.g, Theme.good.b, 0.16)
                            GLabel { id: bTag; anchors.centerIn: parent; font.pixelSize: Theme.caption; font.weight: Font.DemiBold; color: Theme.good; text: bv.plan && bv.plan.read_only ? "Btrfs · Read-Only" : "Btrfs · Writable" }
                        }
                    }
                    GLabel {
                        Layout.fillWidth: true; font.pixelSize: Theme.small; font.family: Theme.mono; color: Theme.fgSecondary
                        text: bv.plan ? (bv.plan.source_subvolume + "  →  " + bv.plan.snapshot_dir) : ""
                    }
                }
                PushButton {
                    text: "Snapshot Now"
                    primary: true
                    tip: "Take an instant Btrfs snapshot of this subvolume now"
                    onClicked: bv.win.btrfsSnapNow(bv.plan.id)
                }
                PushButton {
                    text: "Apply Retention"
                    tip: "Prune older snapshots according to this plan's retention rules"
                    onClicked: bv.win.btrfsRetentionNow(bv.plan.id)
                }
                PushButton {
                    text: "Edit…"
                    tip: "Edit subvolume, snapshot folder, schedule, and retention"
                    onClicked: bv.win.openEditBtrfs(bv.plan)
                }
                PushButton {
                    text: "Delete"
                    destructive: true
                    tip: "Remove this Btrfs snapshot plan and its systemd timer (existing snapshots on disk are kept)"
                    onClicked: bv.win.confirmSheet(
                        "Delete Btrfs plan “" + bv.plan.name + "”?",
                        "Removes the plan and its systemd timer. Existing snapshots on disk are NOT deleted.",
                        "Delete Plan",
                        () => bv.win.deleteBtrfsPlan(bv.plan.id)
                    )
                }
            }

            // Info cards
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Rectangle {
                    Layout.fillWidth: true; implicitHeight: 82; radius: Theme.glassRadius; color: Theme.field; border.color: Theme.separator
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 12; spacing: 3
                        GLabel { text: "Schedule (systemd timer)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        GLabel { text: bv.entry ? bv.entry.schedule_summary : ""; font.weight: Font.DemiBold }
                        GLabel {
                            font.pixelSize: Theme.small; color: Theme.fgSecondary
                            text: (bv.entry && bv.entry.timer && bv.entry.timer.next_run) ? ("Next snapshot: " + bv.entry.timer.next_run) : "Timer not scheduled"
                        }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true; implicitHeight: 82; radius: Theme.glassRadius; color: Theme.field; border.color: Theme.separator
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 12; spacing: 3
                        GLabel { text: "Retention Policy"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        GLabel { Layout.fillWidth: true; text: bv.entry ? bv.entry.retention_summary : ""; font.weight: Font.DemiBold }
                        GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: bv.snaps.length + " local snapshot" + (bv.snaps.length === 1 ? "" : "s") + " on disk" }
                    }
                }
            }

            // Snapshots list
            GLabel { text: "Local Btrfs Snapshots"; font.pixelSize: Theme.title; font.weight: Font.DemiBold }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: snapCol.implicitHeight + 8
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                Column {
                    id: snapCol
                    anchors.left: parent.left; anchors.right: parent.right; y: 4
                    GLabel {
                        visible: bv.snaps.length === 0
                        width: parent.width; height: 54
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        color: Theme.fgSecondary
                        text: "No snapshots found in " + (bv.plan ? bv.plan.snapshot_dir : "") + ". Click Snapshot Now to create one."
                    }
                    Repeater {
                        model: bv.snaps
                        Item {
                            required property var modelData
                            required property int index
                            width: parent.width; height: 54
                            Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14; spacing: 10
                                GIcon { name: "drive-harddisk|folder"; size: 18; tint: Theme.accent }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 1
                                    GLabel { text: modelData.name; font.weight: Font.DemiBold; font.family: Theme.mono }
                                    GLabel {
                                        Layout.fillWidth: true; font.pixelSize: Theme.small; color: Theme.fgSecondary
                                        text: Theme.fmtDateTime(modelData.created_at) + "  (" + Theme.fmtRelTime(modelData.created_at) + ")  ·  " + modelData.path
                                    }
                                }
                                PushButton {
                                    text: "Open in Files"
                                    tip: "Open this snapshot folder directly in Grove / your file manager"
                                    onClicked: bv.win.cn.showInFiles(modelData.path)
                                }
                                PushButton {
                                    text: "Browse & Restore…"
                                    tip: "Pick files or folders to restore instantly using Copy-on-Write reflink"
                                    onClicked: bv.win.openBtrfsBrowser(bv.plan, modelData)
                                }
                                GButton {
                                    iconName: "edit-delete|user-trash"
                                    tip: "Delete this Btrfs snapshot subvolume"
                                    onClicked: bv.win.confirmSheet(
                                        "Delete Btrfs snapshot “" + modelData.name + "”?",
                                        "Runs `btrfs subvolume delete` on " + modelData.path + ".",
                                        "Delete Snapshot",
                                        () => bv.win.btrfsDeleteSnapshot(bv.plan.id, modelData.name)
                                    )
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
