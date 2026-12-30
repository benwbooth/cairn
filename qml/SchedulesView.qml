import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// systemd --user timer dashboard: shows every plan, prune, and check timer,
// its OnCalendar spec, live Next/Last run times, and lets you inspect unit files.
Item {
    id: sv
    property var win
    property string inspectedTitle: ""
    property string inspectedUnitText: ""

    function inspectTimer(t) {
        sv.inspectedTitle = t.unit
        sv.win.api("read_unit_file", { path: t.timer_file }, r1 => {
            if (t.service_file && t.service_file.length > 0) {
                sv.win.api("read_unit_file", { path: t.service_file }, r2 => {
                    sv.inspectedUnitText = "# " + t.timer_file + "\n" + (r1.content || "") + "\n\n# " + t.service_file + "\n" + (r2.content || "")
                })
            } else {
                sv.inspectedUnitText = "# " + t.timer_file + "\n" + (r1.content || "")
            }
        })
    }

    Flickable {
        id: flick
        anchors.fill: parent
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

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 2
                    GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Scheduled Timers"; font.pixelSize: Theme.large; font.weight: Font.DemiBold }
                    GLabel {
                        Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
                        color: Theme.fgSecondary; font.pixelSize: Theme.small
                        text: "Managed natively by " + (sv.win.status.scheduler_backend || "systemd --user timers") + " — zero idle memory when Cairn is closed."
                    }
                }
                PushButton {
                    text: "Sync Timers"
                    primary: true
                    tip: Help.tip("Write and enable native OS backup timers", "synctimers")
                    onClicked: sv.win.syncTimers()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: tCol.implicitHeight + 8
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator

                Column {
                    id: tCol
                    anchors.left: parent.left; anchors.right: parent.right; y: 4
                    GLabel {
                        visible: sv.win.timers.length === 0
                        width: parent.width
                        leftPadding: 14; rightPadding: 14; topPadding: 18; bottomPadding: 18
                        wrapMode: Text.Wrap; elide: Text.ElideNone
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        color: Theme.fgSecondary
                        text: "No scheduled backup plans or maintenance jobs yet."
                    }
                    Repeater {
                        model: sv.win.timers
                        Item {
                            required property var modelData
                            required property int index
                            width: parent.width; height: Math.max(64, timerRow.implicitHeight + 18)
                            Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                            RowLayout {
                                id: timerRow
                                anchors.left: parent.left; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: 14; anchors.rightMargin: 14; spacing: 12
                                Rectangle {
                                    width: 10; height: 10; radius: 5
                                    color: modelData.active ? Theme.good : modelData.enabled ? Theme.warn : Theme.fgTertiary
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 2
                                    GridLayout {
                                        Layout.fillWidth: true
                                        columns: body.width < 680 ? 1 : 2
                                        columnSpacing: 8; rowSpacing: 1
                                        GLabel { Layout.fillWidth: body.width < 680; wrapMode: Text.Wrap; elide: Text.ElideNone; text: modelData.target_name; font.weight: Font.DemiBold }
                                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: modelData.unit; font.family: Theme.mono; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                                    }
                                    GLabel {
                                        Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary
                                        text: modelData.summary + (modelData.calendar ? ("  ·  OnCalendar=" + modelData.calendar) : "") +
                                              (modelData.next_run ? ("  ·  Next: " + modelData.next_run) : "") +
                                              (modelData.last_run ? ("  ·  Last: " + modelData.last_run) : "")
                                    }
                                }
                                Rectangle {
                                    implicitHeight: 22; implicitWidth: stLbl.implicitWidth + 16; radius: 11
                                    color: modelData.active ? Qt.rgba(Theme.good.r, Theme.good.g, Theme.good.b, 0.16)
                                         : modelData.enabled ? Qt.rgba(Theme.warn.r, Theme.warn.g, Theme.warn.b, 0.16)
                                         : Theme.window
                                    GLabel {
                                        id: stLbl; anchors.centerIn: parent; font.pixelSize: Theme.caption; font.weight: Font.DemiBold
                                        color: modelData.active ? Theme.good : modelData.enabled ? Theme.warn : Theme.fgSecondary
                                        text: modelData.active ? "Active" : modelData.enabled ? "Pending Sync" : "Manual"
                                    }
                                }
                                PushButton {
                                    visible: modelData.enabled
                                    text: "Inspect"
                                    tip: "View the generated native timer definition"
                                    onClicked: sv.inspectTimer(modelData)
                                }
                            }
                        }
                    }
                }
            }

            // Unit file preview card
            Rectangle {
                visible: sv.inspectedUnitText !== ""
                Layout.fillWidth: true
                implicitHeight: unitCol.implicitHeight + 24
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                ColumnLayout {
                    id: unitCol
                    anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 12; spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; text: "Generated timer definition — " + sv.inspectedTitle; font.weight: Font.DemiBold }
                        GButton { text: "Copy"; iconName: "edit-copy"; tip: "Copy timer definition to clipboard"; onClicked: { sv.win.cn.copyText(sv.inspectedUnitText); sv.win.toast.show("Copied timer definition") } }
                        GButton { text: "Close"; onClicked: sv.inspectedUnitText = "" }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: unitEdit.implicitHeight + 16
                        radius: Theme.radius
                        color: Theme.window
                        border.color: Theme.separator
                        TextEdit {
                            id: unitEdit
                            anchors.fill: parent; anchors.margins: 8
                            readOnly: true
                            selectByMouse: true
                            font.family: Theme.mono
                            font.pixelSize: Theme.small
                            color: Theme.fg
                            renderType: Text.NativeRendering
                            text: sv.inspectedUnitText
                        }
                    }
                }
            }
        }
    }
}
