import QtQuick

// First-run empty state when no repositories are configured yet.
Item {
    id: es
    property var win

    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width - 80, Math.round(500 * Theme.pt))
        spacing: 14

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: Theme.iconUrl("cairn|drive-harddisk|folder-cloud")
            sourceSize: Qt.size(64, 64)
            width: 64; height: 64
        }
        GLabel {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Encrypted Backups, Built for Hearth"
            font.pixelSize: Theme.large
            font.weight: Font.DemiBold
        }
        GLabel {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
            color: Theme.fgSecondary
            text: "Cairn backs up your folders with restic to any Hearth Cloud Drive (rclone), local disk, NAS, SFTP, or S3 bucket — scheduled cleanly with systemd user timers."
        }
        Item { width: 1; height: 6 }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 10
            PushButton {
                text: "Add Repository…"
                primary: true
                tip: "Connect a Hearth Cloud Drive (rclone), local disk, SFTP, or S3 repository"
                onClicked: es.win.openNewRepo()
            }
            PushButton {
                visible: (es.win.status.rclone || {}).hearth_available === true
                text: "Cloud Drives in Hearth…"
                tip: "Open Hearth Settings › Internet Accounts › Cloud Drives to connect a new cloud drive"
                onClicked: es.win.api("open_hearth_cloud_drives", { arg: "clouddrives:add" })
            }
        }
        GLabel {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
            font.pixelSize: Theme.small
            color: Theme.fgTertiary
            text: {
                const ga = ((es.win.status.hearth_accounts || {}).google_accounts || []).length
                const rc = ((es.win.status.rclone || {}).remotes || []).length
                const parts = []
                if (ga > 0) parts.push(ga + " Hearth Google Drive account" + (ga === 1 ? "" : "s"))
                if (rc > 0) parts.push(rc + " rclone cloud drive" + (rc === 1 ? "" : "s"))
                if (parts.length > 0) return parts.join(" and ") + " ready to use."
                return "Step 1: Add a destination repository.  Step 2: Create a backup plan with a schedule."
            }
        }
    }
}
