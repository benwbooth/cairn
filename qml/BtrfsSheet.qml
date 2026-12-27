import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Guided Add / Edit Btrfs Snapshot Plan sheet: auto-detects mounted Btrfs subvolumes,
// configures snapshot directory, schedule, and GFS retention.
Sheet {
    id: sh
    property var win
    property bool editing: false
    property string planId: ""
    property string errorText: ""
    property bool saving: false

    title: editing ? "Edit Btrfs Snapshot Plan" : "New Btrfs Snapshot Plan"
    width: Math.min(parent ? parent.width - 40 : 620, Math.round(580 * Theme.pt))

    readonly property var mounts: (win && win.status && win.status.btrfs ? win.status.btrfs.mounts : []) || []
    readonly property var presetList: [
        { id: "hourly", label: "Hourly" },
        { id: "daily", label: "Daily" },
        { id: "weekly", label: "Weekly" },
        { id: "interval", label: "Every N hours" },
        { id: "manual", label: "Manual only" }
    ]

    function openNew() {
        editing = false; planId = ""; errorText = ""; saving = false
        nameField.text = "Home Snapshots"
        const firstMount = mounts.length ? (mounts.find(m => m.mount_point === "/home") || mounts[0]).mount_point : "/home"
        sourceField.text = firstMount
        destField.text = firstMount === "/" ? "/.snapshots" : firstMount + "/.snapshots"
        roSwitch.checked = true
        pkexecSwitch.checked = firstMount === "/"
        schedEnabled.checked = true
        presetCombo.currentIndex = 0
        timeField.text = "00:00"
        keepLastField.text = "5"
        keepHourlyField.text = "24"
        keepDailyField.text = "7"
        keepWeeklyField.text = "4"
        keepMonthlyField.text = "6"
        open()
        nameField.forceActiveFocus()
    }

    function openEdit(bp) {
        editing = true; planId = bp.id; errorText = ""; saving = false
        nameField.text = bp.name || ""
        sourceField.text = bp.source_subvolume || ""
        destField.text = bp.snapshot_dir || ""
        roSwitch.checked = bp.read_only !== false
        pkexecSwitch.checked = bp.use_pkexec === true
        schedEnabled.checked = bp.schedule ? bp.schedule.enabled !== false : true
        const pidx = presetList.findIndex(x => x.id === ((bp.schedule || {}).preset || "hourly"))
        presetCombo.currentIndex = pidx >= 0 ? pidx : 0
        timeField.text = (bp.schedule || {}).time || "00:00"
        keepLastField.text = String(bp.keep_last !== undefined ? bp.keep_last : 5)
        keepHourlyField.text = String(bp.keep_hourly !== undefined ? bp.keep_hourly : 24)
        keepDailyField.text = String(bp.keep_daily !== undefined ? bp.keep_daily : 7)
        keepWeeklyField.text = String(bp.keep_weekly !== undefined ? bp.keep_weekly : 4)
        keepMonthlyField.text = String(bp.keep_monthly !== undefined ? bp.keep_monthly : 6)
        open()
    }

    function save() {
        errorText = ""
        saving = true
        const preset = presetList[presetCombo.currentIndex].id
        const plan = {
            id: editing ? planId : "",
            name: nameField.text.trim(),
            source_subvolume: sourceField.text.trim(),
            snapshot_dir: destField.text.trim(),
            read_only: roSwitch.checked,
            use_pkexec: pkexecSwitch.checked,
            schedule: {
                enabled: schedEnabled.checked && preset !== "manual",
                preset: preset,
                time: timeField.text.trim() || "00:00",
                weekday: "Sun",
                day_of_month: 1,
                interval_hours: 4,
                on_calendar: "",
                persistent: true,
                randomized_delay_sec: 120
            },
            keep_last: parseInt(keepLastField.text) || 0,
            keep_hourly: parseInt(keepHourlyField.text) || 0,
            keep_daily: parseInt(keepDailyField.text) || 0,
            keep_weekly: parseInt(keepWeeklyField.text) || 0,
            keep_monthly: parseInt(keepMonthlyField.text) || 0
        }
        sh.win.api("save_btrfs_plan", { plan: plan }, r => {
            sh.saving = false
            sh.close()
            sh.win.toast.show("Saved Btrfs plan “" + r.plan.name + "”")
            sh.win.go("btrfs", r.plan.id)
        }, err => {
            sh.saving = false
            sh.errorText = err
        })
    }

    ColumnLayout {
        width: parent.width
        spacing: 10

        GLabel { text: "Plan Name"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField { id: nameField; Layout.fillWidth: true; placeholderText: "e.g. Home Snapshots" }

        // Quick-pick detected Btrfs mounts
        GLabel { visible: sh.mounts.length > 0; text: "Detected Btrfs Mounts (click to select)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        Flow {
            visible: sh.mounts.length > 0
            Layout.fillWidth: true; spacing: 6
            Repeater {
                model: sh.mounts
                PushButton {
                    required property var modelData
                    text: modelData.mount_point + "  (" + modelData.subvol + ")"
                    tip: "Device " + modelData.device
                    onClicked: {
                        sourceField.text = modelData.mount_point
                        destField.text = modelData.mount_point === "/" ? "/.snapshots" : modelData.mount_point + "/.snapshots"
                        if (modelData.mount_point === "/") pkexecSwitch.checked = true
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true; spacing: 10
            ColumnLayout {
                Layout.fillWidth: true; spacing: 4
                GLabel { text: "Source Subvolume"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                GField { id: sourceField; Layout.fillWidth: true; placeholderText: "/home" }
            }
            ColumnLayout {
                Layout.fillWidth: true; spacing: 4
                GLabel { text: "Snapshots Folder"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                GField { id: destField; Layout.fillWidth: true; placeholderText: "/home/.snapshots" }
            }
        }

        RowLayout {
            Layout.fillWidth: true; spacing: 16
            RowLayout {
                spacing: 8
                GSwitch { id: roSwitch; checked: true; tip: "Immutable read-only snapshots (recommended)" }
                GLabel { text: "Read-only snapshots" }
            }
            RowLayout {
                spacing: 8
                GSwitch { id: pkexecSwitch; checked: false; tip: "Elevate with pkexec when snapshotting root-owned subvolumes" }
                GLabel { text: "Use pkexec (root)" }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

        // Schedule
        RowLayout {
            Layout.fillWidth: true; spacing: 10
            GSwitch { id: schedEnabled; checked: true; tip: "Enable automatic systemd --user timer" }
            GLabel { text: "Schedule"; font.weight: Font.DemiBold }
            GCombo {
                id: presetCombo
                enabled: schedEnabled.checked
                model: sh.presetList.map(x => x.label)
                implicitWidth: 160
            }
            GField {
                id: timeField
                visible: schedEnabled.checked && (presetCombo.currentIndex === 1 || presetCombo.currentIndex === 2)
                implicitWidth: 80
                placeholderText: "02:00"
            }
            Item { Layout.fillWidth: true }
        }

        // Retention
        GLabel { text: "Snapshot Retention (0 = unlimited)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Last"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepLastField; Layout.fillWidth: true } }
            ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Hourly"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepHourlyField; Layout.fillWidth: true } }
            ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Daily"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepDailyField; Layout.fillWidth: true } }
            ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Weekly"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepWeeklyField; Layout.fillWidth: true } }
            ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Monthly"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepMonthlyField; Layout.fillWidth: true } }
        }

        GLabel { visible: sh.errorText !== ""; Layout.fillWidth: true; wrapMode: Text.WordWrap; elide: Text.ElideNone; color: Theme.danger; text: sh.errorText }

        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Item { Layout.fillWidth: true }
            PushButton { text: "Cancel"; onClicked: sh.close() }
            PushButton { text: sh.saving ? "Saving…" : "Save Plan"; primary: true; enabled: !sh.saving; onClicked: sh.save() }
        }
    }
}
