import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Cairn Settings sheet: appearance (follow Hearth / dark / light), notifications,
// scheduler auto-sync, and detected backend tool versions.
Sheet {
    id: sh
    property var win
    property bool saving: false

    title: "Cairn Settings"
    width: Math.min(parent ? parent.width - 40 : 560, Math.round(520 * Theme.pt))

    function openSettings() {
        const s = (sh.win.status.config || {}).settings || {}
        const a = s.appearance || "auto"
        appSeg.current = a === "dark" ? 1 : a === "light" ? 2 : 0
        notifErrSwitch.checked = s.notify_error !== false
        notifOkSwitch.checked = s.notify_success === true
        autoSyncSwitch.checked = s.systemd_auto_sync !== false
        resticField.text = s.restic_binary || ""
        rcloneField.text = s.rclone_binary || ""
        saving = false
        open()
    }

    function save() {
        saving = true
        const settings = {
            appearance: appSeg.current === 1 ? "dark" : appSeg.current === 2 ? "light" : "auto",
            notify_error: notifErrSwitch.checked,
            notify_success: notifOkSwitch.checked,
            systemd_auto_sync: autoSyncSwitch.checked,
            restic_binary: resticField.text.trim(),
            rclone_binary: rcloneField.text.trim()
        }
        sh.win.api("save_settings", { settings: settings }, () => {
            sh.saving = false
            sh.close()
            sh.win.toast.show("Settings saved")
        }, err => {
            sh.saving = false
            sh.win.toast.show(err, [], true)
        })
    }

    ColumnLayout {
        width: parent.width
        spacing: 12

        // Appearance
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Appearance"; font.weight: Font.DemiBold }
                GLabel { Layout.fillWidth: true; font.pixelSize: Theme.small; color: Theme.fgSecondary; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Follow Hearth's light/dark theme and accent color, or pick one." }
            }
            Segmented {
                id: appSeg
                model: [
                    { text: "Hearth", tip: "Match Hearth's current light/dark setting" },
                    { text: "Dark", tip: "Always dark" },
                    { text: "Light", tip: "Always light" }
                ]
                onPicked: i => appSeg.current = i
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

        // Notifications
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Notify on Backup Errors & Warnings"; font.weight: Font.DemiBold }
                GLabel { Layout.fillWidth: true; font.pixelSize: Theme.small; color: Theme.fgSecondary; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Send a desktop notification whenever a backup or snapshot fails." }
            }
            GSwitch { id: notifErrSwitch }
        }
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Notify on Successful Scheduled Backups"; font.weight: Font.DemiBold }
                GLabel { Layout.fillWidth: true; font.pixelSize: Theme.small; color: Theme.fgSecondary; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Show a summary notification after background timer runs succeed." }
            }
            GSwitch { id: notifOkSwitch }
        }
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Auto-sync Scheduled Timers"; font.weight: Font.DemiBold }
                GLabel { Layout.fillWidth: true; font.pixelSize: Theme.small; color: Theme.fgSecondary; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Automatically update " + (sh.win.status.scheduler_backend || "systemd --user timers") + " when saving plans." }
            }
            GSwitch { id: autoSyncSwitch }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

        // Backend tools
        GLabel { text: "Detected Backends"; font.weight: Font.DemiBold }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: bCol.implicitHeight + 16
            radius: Theme.radius; color: Theme.field; border.color: Theme.separator
            ColumnLayout {
                id: bCol; anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 8; spacing: 4
                GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; font.family: Theme.mono; text: "restic:  " + (sh.win.status.restic_version || "not found") }
                GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; font.family: Theme.mono; text: "rclone:  " + (((sh.win.status.rclone || {}).version) || "not found") }
                GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; font.family: Theme.mono; text: "btrfs:   " + (((sh.win.status.btrfs || {}).version) || "not detected") }
                GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; font.family: Theme.mono; text: "timers:  " + (sh.win.status.scheduler_backend || "systemd --user") }
            }
        }

        RowLayout {
            Layout.fillWidth: true; spacing: 8
            ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Custom restic path (optional)"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: resticField; Layout.fillWidth: true; placeholderText: "restic (from PATH)" } }
            ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Custom rclone path (optional)"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: rcloneField; Layout.fillWidth: true; placeholderText: "rclone (from PATH)" } }
        }

        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Item { Layout.fillWidth: true }
            PushButton { text: "Cancel"; onClicked: sh.close() }
            PushButton { text: sh.saving ? "Saving…" : "Save Settings"; primary: true; enabled: !sh.saving; onClicked: sh.save() }
        }
    }
}
