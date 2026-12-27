import QtQuick
import QtQuick.Controls.Basic

// Finder / Hearth-style sidebar: Cairn overview & feeds, Backup Plans, Repositories.
Rectangle {
    id: sb
    property var win
    color: Theme.sidebar

    component NavRow: Item {
        id: r
        property string label: ""
        property string icon: ""
        property bool selected: false
        property int count: 0
        property bool alert: false
        property color dotColor: "transparent"
        property string tip: ""
        signal clicked()
        width: parent ? parent.width : 220
        height: Theme.sidebarRow

        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            radius: Theme.radius
            color: r.selected ? Theme.accent : ma.containsMouse ? Theme.hover : "transparent"
        }
        Row {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.right: badgeRow.left
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            GIcon {
                name: r.icon
                size: 16
                anchors.verticalCenter: parent.verticalCenter
                tint: r.selected ? Theme.accentText : Theme.fgSecondary
            }
            GLabel {
                text: r.label
                color: r.selected ? Theme.accentText : Theme.fg
                width: Math.max(20, parent.width - 24)
            }
        }
        Row {
            id: badgeRow
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6
            Rectangle {
                visible: r.dotColor.a > 0
                width: 7; height: 7; radius: 3.5
                anchors.verticalCenter: parent.verticalCenter
                color: r.selected ? Theme.accentText : r.dotColor
            }
            Rectangle {
                visible: r.count > 0
                height: 17; width: Math.max(17, n.implicitWidth + 10); radius: 8.5
                anchors.verticalCenter: parent.verticalCenter
                color: r.selected ? Qt.rgba(1, 1, 1, 0.25) : r.alert ? Theme.danger : Theme.field
                GLabel {
                    id: n
                    anchors.centerIn: parent
                    text: String(r.count)
                    font.pixelSize: Theme.caption
                    font.bold: true
                    color: r.alert || r.selected ? "white" : Theme.fgSecondary
                }
            }
        }
        MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: r.clicked() }
        GTip { visible: ma.containsMouse && r.tip !== ""; text: r.tip }
    }

    component SectionHeader: Item {
        property string label: ""
        property bool canAdd: false
        property string addTip: ""
        signal addClicked()
        width: parent ? parent.width : 220
        height: Math.round(30 * Theme.pt)
        GLabel {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 4
            text: parent.label
            font.pixelSize: Theme.small
            font.weight: Font.DemiBold
            color: Theme.fgSecondary
        }
        GButton {
            visible: parent.canAdd
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.bottom: parent.bottom
            implicitHeight: 22
            iconName: "list-add"
            iconSize: 13
            tip: parent.addTip
            onClicked: parent.addClicked()
        }
    }

    Flickable {
        id: sideFlick
        anchors.fill: parent
        anchors.topMargin: 6
        contentHeight: col.implicitHeight + 20
        clip: true
        ScrollBar.vertical: GScrollBar {}
        KineticWheel { flickable: sideFlick; notch: Theme.sidebarRow * 2 }

        Column {
            id: col
            width: parent.width

            SectionHeader { label: "Cairn" }
            NavRow {
                label: "Overview"
                icon: "view-dashboard|go-home|computer"
                selected: sb.win.page === "overview"
                count: sb.win.liveOps.length
                tip: Help.tip("Backup health, active runs, and upcoming schedules", "overview")
                onClicked: sb.win.go("overview")
            }
            NavRow {
                label: "Activity"
                icon: "document-open-recent|view-history|appointment-soon"
                selected: sb.win.page === "activity"
                count: sb.win.recentErrorCount
                alert: sb.win.recentErrorCount > 0
                tip: Help.tip("Backup, restore, prune, and check history", "activity")
                onClicked: sb.win.go("activity")
            }
            NavRow {
                label: "Schedules"
                icon: "clock|preferences-system-time|appointment-soon"
                selected: sb.win.page === "schedules"
                count: sb.win.activeTimerCount
                tip: Help.tip("Manage systemd --user backup timers", "schedules")
                onClicked: sb.win.go("schedules")
            }

            Item { width: 1; height: 6 }
            SectionHeader {
                label: "Backup Plans"
                canAdd: sb.win.repos.length > 0
                addTip: Help.tip("Create a new backup plan", "newplan")
                onAddClicked: sb.win.openNewPlan()
            }
            Repeater {
                model: sb.win.plans
                NavRow {
                    required property var modelData
                    readonly property var p: modelData.plan
                    readonly property bool isRunning: sb.win.liveForPlan(p.id) !== null
                    label: p.name
                    icon: "document-save|folder-sync|folder"
                    selected: sb.win.page === "plan" && sb.win.selectedId === p.id
                    dotColor: isRunning ? Theme.accent : modelData.last_backup ? Theme.statusColor(modelData.last_backup.status) : Theme.fgTertiary
                    tip: p.name + " — " + (modelData.schedule_summary || "Manual")
                    onClicked: sb.win.go("plan", p.id)
                }
            }
            NavRow {
                visible: sb.win.plans.length === 0 && sb.win.repos.length > 0
                label: "Add Backup Plan…"
                icon: "list-add"
                tip: "Create your first scheduled backup plan"
                onClicked: sb.win.openNewPlan()
            }

            Item { visible: sb.win.btrfsVisible; width: 1; height: 6 }
            SectionHeader {
                visible: sb.win.btrfsVisible
                label: "Btrfs Snapshots"
                canAdd: true
                addTip: "Create a scheduled local Btrfs subvolume snapshot plan"
                onAddClicked: sb.win.openNewBtrfs()
            }
            Repeater {
                model: sb.win.btrfsVisible ? sb.win.btrfsPlans : []
                NavRow {
                    required property var modelData
                    readonly property var bp: modelData.plan
                    label: bp.name
                    icon: "drive-harddisk|camera-photo|view-history"
                    selected: sb.win.page === "btrfs" && sb.win.selectedId === bp.id
                    count: modelData.snapshots_count || 0
                    tip: bp.source_subvolume + " → " + bp.snapshot_dir + " (" + (modelData.schedule_summary || "Manual") + ")"
                    onClicked: sb.win.go("btrfs", bp.id)
                }
            }
            NavRow {
                visible: sb.win.btrfsVisible && sb.win.btrfsPlans.length === 0
                label: "Add Btrfs Plan…"
                icon: "list-add"
                tip: "Schedule local instant Btrfs snapshots for a subvolume"
                onClicked: sb.win.openNewBtrfs()
            }

            Item { width: 1; height: 6 }
            SectionHeader {
                label: "Repositories"
                canAdd: true
                addTip: Help.tip("Add a restic repository (Hearth Cloud Drive, local, SFTP, S3…)", "newrepo")
                onAddClicked: sb.win.openNewRepo()
            }
            Repeater {
                model: sb.win.repos
                NavRow {
                    required property var modelData
                    readonly property var r: modelData.repo
                    label: r.name
                    icon: r.kind === "hearth_google" ? "folder-gdrive|folder-cloud" : r.kind === "rclone" ? "folder-cloud|network-server" : r.kind === "local" ? "drive-harddisk|folder" : "network-server|folder-remote"
                    selected: sb.win.page === "repo" && sb.win.selectedId === r.id
                    tip: r.uri
                    onClicked: sb.win.go("repo", r.id)
                }
            }
            NavRow {
                visible: sb.win.repos.length === 0
                label: "Add Repository…"
                icon: "list-add"
                tip: "Connect a Hearth Cloud Drive or local folder as a restic repository"
                onClicked: sb.win.openNewRepo()
            }
        }
    }
}
