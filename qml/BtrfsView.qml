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
            GridLayout {
                Layout.fillWidth: true
                columns: body.width < 700 ? 1 : 2
                columnSpacing: 8
                rowSpacing: 8
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 2
                    RowLayout {
                        Layout.fillWidth: true; spacing: 8
                        GLabel { text: bv.plan ? bv.plan.name : ""; font.pixelSize: Theme.large; font.weight: Font.DemiBold }
                        Rectangle {
                            implicitHeight: 22; implicitWidth: bTag.implicitWidth + 14; radius: 11
                            color: Qt.rgba(Theme.good.r, Theme.good.g, Theme.good.b, 0.16)
                            GLabel { id: bTag; anchors.centerIn: parent; font.pixelSize: Theme.caption; font.weight: Font.DemiBold; color: Theme.good; text: bv.plan && bv.plan.read_only ? "Btrfs · Read-Only" : "Btrfs · Writable" }
                        }
                        Item { Layout.fillWidth: true }
                    }
                    GLabel {
                        Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                        font.pixelSize: Theme.small; font.family: Theme.mono; color: Theme.fgSecondary
                        text: bv.plan ? (bv.plan.source_subvolume + "  →  " + bv.plan.snapshot_dir) : ""
                    }
                }
                RowLayout {
                    Layout.fillWidth: false
                    Layout.alignment: body.width < 700 ? Qt.AlignLeft : (Qt.AlignRight | Qt.AlignVCenter)
                    spacing: 8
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
            }

            // Info cards
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.preferredWidth: 1
                    implicitHeight: Math.max(82, schedCol.implicitHeight + 24)
                    radius: Theme.glassRadius; color: Theme.field; border.color: Theme.separator
                    ColumnLayout {
                        id: schedCol
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 12; spacing: 3
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Schedule (systemd timer)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: bv.entry ? bv.entry.schedule_summary : ""; font.weight: Font.DemiBold }
                        GLabel {
                            Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                            font.pixelSize: Theme.small; color: Theme.fgSecondary
                            text: (bv.entry && bv.entry.timer && bv.entry.timer.next_run) ? ("Next snapshot: " + bv.entry.timer.next_run) : "Timer not scheduled"
                        }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.preferredWidth: 1
                    implicitHeight: Math.max(82, retCol.implicitHeight + 24)
                    radius: Theme.glassRadius; color: Theme.field; border.color: Theme.separator
                    ColumnLayout {
                        id: retCol
                        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 12; spacing: 3
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Retention Policy"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: bv.entry ? bv.entry.retention_summary : ""; font.weight: Font.DemiBold }
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary; text: bv.snaps.length + " local snapshot" + (bv.snaps.length === 1 ? "" : "s") + " on disk" }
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
                        width: parent.width
                        leftPadding: 14; rightPadding: 14; topPadding: 16; bottomPadding: 16
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        color: Theme.fgSecondary
                        text: "No snapshots found in " + (bv.plan ? bv.plan.snapshot_dir : "") + ". Click Snapshot Now to create one."
                    }
                    Repeater {
                        model: bv.snaps
                        Item {
                            required property var modelData
                            required property int index
                            width: parent.width; height: Math.max(54, snapRow.implicitHeight + 16)
                            Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                            GridLayout {
                                id: snapRow
                                anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: 14; anchors.rightMargin: 14
                                columns: body.width < 640 ? 1 : 2
                                columnSpacing: 10; rowSpacing: 8
                                RowLayout {
                                    Layout.fillWidth: true; spacing: 10
                                    GIcon { name: "drive-harddisk|folder"; size: 18; tint: Theme.accent }
                                    ColumnLayout {
                                        Layout.fillWidth: true; spacing: 1
                                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: modelData.name; font.weight: Font.DemiBold; font.family: Theme.mono }
                                        GLabel {
                                            Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary
                                            text: Theme.fmtDateTime(modelData.created_at) + "  (" + Theme.fmtRelTime(modelData.created_at) + ")  ·  " + modelData.path
                                        }
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: false
                                    Layout.alignment: body.width < 640 ? Qt.AlignLeft : (Qt.AlignRight | Qt.AlignVCenter)
                                    spacing: 10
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
}
