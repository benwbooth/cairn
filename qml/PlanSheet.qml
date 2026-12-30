import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Guided Add / Edit Backup Plan sheet:
// Choose folders, toggle smart exclusion presets, build a systemd schedule
// with live calendar validation, configure GFS retention, and add hooks.
Sheet {
    id: sh
    property var win
    property bool editing: false
    property string planId: ""
    property var pathsList: []
    property var excludesList: []
    // Hooks other than before/after backup (none in the form): kept as they
    // are on save, which replaces the whole plan.
    property var extraHooks: []
    property string calPreview: ""
    property string errorText: ""
    property bool saving: false

    title: editing ? "Edit Backup Plan" : "New Backup Plan"
    width: Math.min(parent ? parent.width - 40 : 700, Math.round(660 * Theme.pt))

    readonly property var presets: [
        { id: "daily", label: "Daily" },
        { id: "hourly", label: "Hourly" },
        { id: "weekly", label: "Weekly" },
        { id: "monthly", label: "Monthly" },
        { id: "interval", label: "Every N hours" },
        { id: "calendar", label: "Custom OnCalendar" },
        { id: "manual", label: "Manual only" }
    ]
    readonly property var weekdays: ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"]
    readonly property var exPresets: (win && win.status && win.status.exclude_presets) ? win.status.exclude_presets : []

    function openNew(preselectRepoId) {
        editing = false; planId = ""; errorText = ""; calPreview = ""; saving = false
        nameField.text = ""
        const repos = sh.win.repos || []
        const ridx = preselectRepoId ? repos.findIndex(r => r.repo.id === preselectRepoId) : 0
        repoCombo.currentIndex = ridx >= 0 ? ridx : 0
        pathsList = []
        excludesList = ["**/.cache/**", "**/node_modules/**", "**/target/debug/**", "**/target/release/**", "**/.Trash*/**"]
        exCachesCheck.checked = true
        oneFsCheck.checked = false
        schedSwitch.checked = true
        presetCombo.currentIndex = 0
        timeField.text = "02:00"
        weekdayCombo.currentIndex = 0
        domField.text = "1"
        intervalField.text = "4"
        customCalField.text = ""
        persistCheck.checked = true
        retSwitch.checked = true
        keepLastField.text = "5"
        keepHourlyField.text = "24"
        keepDailyField.text = "14"
        keepWeeklyField.text = "8"
        keepMonthlyField.text = "12"
        keepYearlyField.text = "3"
        pruneAfterCheck.checked = false
        preHookField.text = ""
        postHookField.text = ""
        tagsField.text = ""
        delayField.text = "300"
        keepWithinField.text = ""
        planFlagsField.text = ""
        extraHooks = []
        open()
        nameField.forceActiveFocus()
    }

    function openEdit(p) {
        editing = true; planId = p.id; errorText = ""; calPreview = ""; saving = false
        nameField.text = p.name || ""
        const repos = sh.win.repos || []
        const ridx = repos.findIndex(r => r.repo.id === p.repo_id)
        repoCombo.currentIndex = ridx >= 0 ? ridx : 0
        pathsList = (p.paths || []).slice()
        excludesList = (p.excludes || []).slice()
        exCachesCheck.checked = p.exclude_caches !== false
        oneFsCheck.checked = p.one_file_system === true
        const sc = p.schedule || {}
        schedSwitch.checked = sc.enabled !== false
        const pidx = presets.findIndex(x => x.id === (sc.preset || "daily"))
        presetCombo.currentIndex = pidx >= 0 ? pidx : 0
        timeField.text = sc.time || "02:00"
        const widx = weekdays.indexOf(sc.weekday || "Sun")
        weekdayCombo.currentIndex = widx >= 0 ? widx : 0
        domField.text = String(sc.day_of_month || 1)
        intervalField.text = String(sc.interval_hours || 4)
        customCalField.text = sc.on_calendar || ""
        persistCheck.checked = sc.persistent !== false
        const rt = p.retention || {}
        retSwitch.checked = rt.enabled !== false
        keepLastField.text = rt.keep_last ? String(rt.keep_last) : ""
        keepHourlyField.text = rt.keep_hourly ? String(rt.keep_hourly) : ""
        keepDailyField.text = rt.keep_daily ? String(rt.keep_daily) : ""
        keepWeeklyField.text = rt.keep_weekly ? String(rt.keep_weekly) : ""
        keepMonthlyField.text = rt.keep_monthly ? String(rt.keep_monthly) : ""
        keepYearlyField.text = rt.keep_yearly ? String(rt.keep_yearly) : ""
        pruneAfterCheck.checked = rt.prune_after_forget === true
        const hooks = p.hooks || []
        const hPre = hooks.find(h => h.condition === "before_backup")
        const hPost = hooks.find(h => h.condition === "after_backup")
        preHookField.text = hPre ? hPre.command : ""
        postHookField.text = hPost ? hPost.command : ""
        tagsField.text = (p.tags || []).filter(t => !t.startsWith("cairn:plan:")).join(", ")
        delayField.text = String(sc.randomized_delay_sec !== undefined ? sc.randomized_delay_sec : 300)
        keepWithinField.text = rt.keep_within || ""
        planFlagsField.text = (p.flags || []).join(" ")
        extraHooks = hooks.filter(h => h.condition !== "before_backup" && h.condition !== "after_backup")
        open()
    }

    function addPath(p) {
        p = (p || "").trim()
        if (!p || pathsList.indexOf(p) >= 0) return
        const next = pathsList.slice(); next.push(p); pathsList = next
    }
    function removePath(p) { pathsList = pathsList.filter(x => x !== p) }

    function togglePresetPatterns(pats) {
        const allPresent = pats.every(x => excludesList.indexOf(x) >= 0)
        if (allPresent) excludesList = excludesList.filter(x => pats.indexOf(x) < 0)
        else {
            const next = excludesList.slice()
            for (const x of pats) if (next.indexOf(x) < 0) next.push(x)
            excludesList = next
        }
    }

    function optInt(s) {
        const n = parseInt((s || "").trim())
        return (!isNaN(n) && n > 0) ? n : null
    }

    function save() {
        errorText = ""
        const repos = sh.win.repos || []
        if (!repos.length || repoCombo.currentIndex < 0) { errorText = "Add a repository first."; return }
        if (!nameField.text.trim()) { errorText = "Enter a backup plan name."; return }
        if (!pathsList.length) { errorText = "Add at least one folder to back up."; return }
        saving = true
        const preset = presets[presetCombo.currentIndex].id
        const hooks = []
        if (preHookField.text.trim()) hooks.push({ condition: "before_backup", command: preHookField.text.trim() })
        if (postHookField.text.trim()) hooks.push({ condition: "after_backup", command: postHookField.text.trim() })
        const tags = tagsField.text.split(",").map(s => s.trim()).filter(s => s.length > 0)

        const plan = {
            id: editing ? planId : "",
            name: nameField.text.trim(),
            repo_id: repos[repoCombo.currentIndex].repo.id,
            paths: pathsList,
            excludes: excludesList,
            exclude_caches: exCachesCheck.checked,
            one_file_system: oneFsCheck.checked,
            tags: tags,
            schedule: {
                enabled: schedSwitch.checked && preset !== "manual",
                preset: preset,
                time: timeField.text.trim() || "02:00",
                weekday: weekdays[weekdayCombo.currentIndex] || "Sun",
                day_of_month: parseInt(domField.text) || 1,
                interval_hours: parseInt(intervalField.text) || 4,
                on_calendar: customCalField.text.trim(),
                persistent: persistCheck.checked,
                randomized_delay_sec: (() => { const d = parseInt(delayField.text); return isNaN(d) || d < 0 ? 300 : d })()
            },
            retention: {
                enabled: retSwitch.checked,
                mode: "time_bucketed",
                keep_last: optInt(keepLastField.text),
                keep_hourly: optInt(keepHourlyField.text),
                keep_daily: optInt(keepDailyField.text),
                keep_weekly: optInt(keepWeeklyField.text),
                keep_monthly: optInt(keepMonthlyField.text),
                keep_yearly: optInt(keepYearlyField.text),
                keep_within: keepWithinField.text.trim() || null,
                prune_after_forget: pruneAfterCheck.checked
            },
            hooks: hooks.concat(extraHooks),
            flags: planFlagsField.text.trim().split(/\s+/).filter(f => f.length > 0)
        }

        sh.win.api("save_plan", { plan: plan }, r => {
            sh.saving = false
            sh.close()
            sh.win.toast.show("Saved backup plan “" + r.plan.name + "”")
            sh.win.go("plan", r.plan.id)
        }, err => {
            sh.saving = false
            sh.errorText = err
        })
    }

    Flickable {
        id: sf
        width: parent.width
        height: Math.min(contentHeight, sh.parent ? sh.parent.height - 230 : 480)
        contentWidth: width
        contentHeight: form.implicitHeight + 6
        clip: true
        ScrollBar.vertical: GScrollBar {}
        KineticWheel { flickable: sf }

        ColumnLayout {
            id: form
            width: sf.width - 8
            spacing: 10

            RowLayout {
                Layout.fillWidth: true; spacing: 10
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 4
                    GLabel { text: "Plan Name"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    GField { id: nameField; Layout.fillWidth: true; placeholderText: "e.g. Documents & Code" }
                }
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 4
                    GLabel { text: "Destination Repository"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                    GCombo {
                        id: repoCombo
                        Layout.fillWidth: true
                        model: (sh.win.repos || []).map(r => r.repo.name)
                    }
                }
            }

            // Folders to back up
            RowLayout {
                Layout.fillWidth: true
                GLabel { Layout.fillWidth: true; text: "Folders to Back Up"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                PushButton {
                    text: "Choose Folder…"
                    tip: "Pick a folder using your desktop's file chooser"
                    onClicked: Async.call(sh.win.cn, k => sh.win.cn.chooseFolder(k, ""), r => { if (r && r.folder) sh.addPath(r.folder) })
                }
            }
            RowLayout {
                Layout.fillWidth: true; spacing: 8
                GField {
                    id: manualPathField; Layout.fillWidth: true
                    placeholderText: "Or type a path (e.g. /home/ben/Documents) and press Enter"
                    onAccepted: { sh.addPath(text); text = "" }
                }
                PushButton { text: "Add"; onClicked: { sh.addPath(manualPathField.text); manualPathField.text = "" } }
            }
            Flow {
                id: pathsFlow
                Layout.fillWidth: true; Layout.preferredWidth: 1; spacing: 6
                Repeater {
                    model: sh.pathsList
                    Rectangle {
                        required property string modelData
                        height: 26; width: Math.min(pRow.implicitWidth + 16, pathsFlow.width); radius: 13
                        color: Theme.field; border.color: Theme.separator
                        Row {
                            id: pRow; anchors.centerIn: parent; spacing: 6
                            GLabel {
                                id: pText
                                text: modelData; font.family: Theme.mono; font.pixelSize: Theme.small
                                width: Math.min(implicitWidth, pathsFlow.width - 40); elide: Text.ElideMiddle
                                anchors.verticalCenter: parent.verticalCenter
                                GTip { text: modelData; visible: pHover.hovered && pText.truncated }
                                HoverHandler { id: pHover }
                            }
                            GLabel {
                                text: "×"; font.bold: true; color: Theme.fgSecondary; anchors.verticalCenter: parent.verticalCenter
                                MouseArea { anchors.fill: parent; anchors.margins: -4; cursorShape: Qt.PointingHandCursor; onClicked: sh.removePath(modelData) }
                                GTip { text: "Remove " + modelData; visible: pRemoveHover.hovered }
                                HoverHandler { id: pRemoveHover }
                            }
                        }
                    }
                }
            }

            // Smart Exclusions
            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }
            GLabel { text: "Exclusions (click presets to toggle)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
            Flow {
                Layout.fillWidth: true; spacing: 6
                Repeater {
                    model: sh.exPresets
                    PushButton {
                        required property var modelData
                        readonly property bool active: (modelData.patterns || []).every(x => sh.excludesList.indexOf(x) >= 0)
                        text: (active ? "✓ " : "+ ") + modelData.name
                        primary: active
                        tip: modelData.description + " (" + (modelData.patterns || []).join(", ") + ")"
                        onClicked: sh.togglePresetPatterns(modelData.patterns || [])
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true; spacing: 8
                GField {
                    id: exField; Layout.fillWidth: true
                    placeholderText: "Add custom exclude pattern (e.g. *.tmp or **/build/**)"
                    onAccepted: {
                        const v = text.trim()
                        if (v && sh.excludesList.indexOf(v) < 0) { const n = sh.excludesList.slice(); n.push(v); sh.excludesList = n }
                        text = ""
                    }
                }
                GCheck { id: exCachesCheck; text: "Skip CACHEDIR.TAG"; tip: "Pass --exclude-caches to restic" }
                GCheck { id: oneFsCheck; text: "One filesystem"; tip: "Do not cross mountpoints (--one-file-system)" }
            }
            // Each exclusion is a chip with its own remove button (long
            // patterns are shortened in the middle; the tooltip has it whole).
            Flow {
                id: exFlow
                visible: sh.excludesList.length > 0
                Layout.fillWidth: true; Layout.preferredWidth: 1; spacing: 6
                Repeater {
                    model: sh.excludesList
                    Rectangle {
                        required property string modelData
                        height: 24; width: Math.min(exRow.implicitWidth + 16, exFlow.width); radius: 12
                        color: Theme.field; border.color: Theme.separator
                        Row {
                            id: exRow; anchors.centerIn: parent; spacing: 6
                            GLabel {
                                id: exText
                                text: modelData; font.family: Theme.mono; font.pixelSize: Theme.caption; color: Theme.fgSecondary
                                width: Math.min(implicitWidth, exFlow.width - 40); elide: Text.ElideMiddle
                                anchors.verticalCenter: parent.verticalCenter
                                GTip { text: modelData; visible: exHover.hovered && exText.truncated }
                                HoverHandler { id: exHover }
                            }
                            GLabel {
                                text: "×"; font.bold: true; color: Theme.fgSecondary; anchors.verticalCenter: parent.verticalCenter
                                MouseArea { anchors.fill: parent; anchors.margins: -4; cursorShape: Qt.PointingHandCursor; onClicked: sh.excludesList = sh.excludesList.filter(x => x !== modelData) }
                                GTip { text: "Stop excluding " + modelData; visible: exRemoveHover.hovered }
                                HoverHandler { id: exRemoveHover }
                            }
                        }
                    }
                }
            }

            // Schedule
            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                GSwitch { id: schedSwitch; checked: true; tip: "Schedule automatic backups via native OS scheduler" }
                GLabel { text: "Schedule"; font.weight: Font.DemiBold }
                GCombo { id: presetCombo; enabled: schedSwitch.checked; model: sh.presets.map(x => x.label); implicitWidth: 160 }
                GCombo {
                    id: weekdayCombo
                    visible: schedSwitch.checked && presetCombo.currentIndex === 2
                    model: sh.weekdays; implicitWidth: 82
                }
                GField {
                    id: domField
                    visible: schedSwitch.checked && presetCombo.currentIndex === 3
                    implicitWidth: 56; placeholderText: "Day"
                }
                GField {
                    id: timeField
                    visible: schedSwitch.checked && (presetCombo.currentIndex === 0 || presetCombo.currentIndex === 2 || presetCombo.currentIndex === 3)
                    implicitWidth: 74; placeholderText: "02:00"
                }
                GField {
                    id: intervalField
                    visible: schedSwitch.checked && presetCombo.currentIndex === 4
                    implicitWidth: 64; placeholderText: "4h"
                }
                Item { Layout.fillWidth: true }
                GCheck { id: persistCheck; enabled: schedSwitch.checked; text: "Catch up missed"; tip: "Run missed backup after sleep/reboot (Persistent=true)" }
            }
            RowLayout {
                visible: schedSwitch.checked && presetCombo.currentIndex === 5
                Layout.fillWidth: true; spacing: 8
                GField { id: customCalField; Layout.fillWidth: true; placeholderText: "systemd OnCalendar (e.g. Mon..Fri *-*-* 18:00:00)" }
                PushButton {
                    text: "Check"
                    onClicked: sh.win.api("validate_calendar", { expr: customCalField.text }, r => sh.calPreview = "Next: " + (r.next || r.normalized), e => sh.calPreview = "Invalid: " + e)
                }
            }
            RowLayout {
                visible: schedSwitch.checked
                Layout.fillWidth: true; spacing: 8
                Item { Layout.fillWidth: true }
                GLabel { text: "Start up to"; color: Theme.fgSecondary }
                GField { id: delayField; implicitWidth: 64; placeholderText: "300"; tip: "Start up to this many seconds after the scheduled time, at random, so plans scheduled together don't all start at once (RandomizedDelaySec). 0 starts exactly on time" }
                GLabel { text: "seconds late, at random"; color: Theme.fgSecondary }
            }
            GLabel { visible: sh.calPreview !== ""; Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary; text: sh.calPreview }

            // Retention policy
            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }
            RowLayout {
                Layout.fillWidth: true; spacing: 10
                GSwitch { id: retSwitch; checked: true; tip: "Automatically forget old snapshots after backup" }
                GLabel { text: "Retention Policy (GFS)"; font.weight: Font.DemiBold }
                Item { Layout.fillWidth: true }
                GCheck { id: pruneAfterCheck; enabled: retSwitch.checked; text: "Prune after forget"; tip: "Also run --prune right after forgetting (slower over cloud)" }
            }
            RowLayout {
                visible: retSwitch.checked
                Layout.fillWidth: true; spacing: 8
                ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Last"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepLastField; Layout.fillWidth: true } }
                ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Hourly"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepHourlyField; Layout.fillWidth: true } }
                ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Daily"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepDailyField; Layout.fillWidth: true } }
                ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Weekly"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepWeeklyField; Layout.fillWidth: true } }
                ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Monthly"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepMonthlyField; Layout.fillWidth: true } }
                ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Yearly"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepYearlyField; Layout.fillWidth: true } }
                ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Within"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: keepWithinField; Layout.fillWidth: true; placeholderText: "e.g. 30d"; tip: "Also keep every snapshot newer than this, whatever the counts say (restic --keep-within: 30d, 6m, 1y2m)" } }
            }

            // Hooks & Tags
            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }
            RowLayout {
                Layout.fillWidth: true; spacing: 8
                ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Pre-backup Hook (optional)"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: preHookField; Layout.fillWidth: true; placeholderText: "Shell command before backup" } }
                ColumnLayout { Layout.fillWidth: true; spacing: 2; GLabel { text: "Post-backup Hook (optional)"; font.pixelSize: Theme.caption; color: Theme.fgSecondary } GField { id: postHookField; Layout.fillWidth: true; placeholderText: "Shell command after backup" } }
            }
            RowLayout {
                Layout.fillWidth: true; spacing: 8
                GLabel { text: "Extra Tags"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                GField { id: tagsField; Layout.fillWidth: true; placeholderText: "Comma-separated tags (optional)"; tip: "Extra restic tags for this plan's snapshots, separated by commas (Cairn adds its own plan tag)" }
            }
            RowLayout {
                Layout.fillWidth: true; spacing: 8
                GLabel { text: "Extra Flags"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                GField { id: planFlagsField; Layout.fillWidth: true; placeholderText: "Extra restic backup flags (optional, e.g. --read-concurrency 4)"; tip: "Flags added to this plan's restic backup command, separated by spaces" }
            }
        }
    }

    GLabel { visible: sh.errorText !== ""; width: parent.width; wrapMode: Text.WordWrap; elide: Text.ElideNone; color: Theme.danger; text: sh.errorText }

    Rectangle { width: parent.width; height: 1; color: Theme.separator }

    RowLayout {
        width: parent.width; spacing: 8
        Item { Layout.fillWidth: true }
        PushButton { text: "Cancel"; onClicked: sh.close() }
        PushButton { text: sh.saving ? "Saving…" : "Save Plan"; primary: true; enabled: !sh.saving; onClicked: sh.save() }
    }
}
