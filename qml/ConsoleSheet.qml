import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Backrest-style Restic Command Runner for a configured repository.
Sheet {
    id: sh
    property var win
    property var repo: null
    property bool running: false
    property string outputText: ""
    property int exitCode: 0

    title: "Restic Console — " + (repo ? repo.name : "")
    width: Math.min(parent ? parent.width - 40 : 720, Math.round(680 * Theme.pt))

    function openFor(r) {
        repo = r; running = false; outputText = ""; exitCode = 0
        cmdField.text = "snapshots"
        open()
        cmdField.forceActiveFocus()
    }

    function runCmd(text) {
        const c = (text !== undefined ? text : cmdField.text).trim()
        if (!c || !repo) return
        cmdField.text = c
        running = true; outputText = "Running `restic " + c + "`…"
        sh.win.api("raw_command", { repo_id: repo.id, command: c }, r => {
            sh.running = false
            sh.exitCode = r.code || 0
            sh.outputText = r.output || "(no output)"
        }, err => {
            sh.running = false
            sh.exitCode = 1
            sh.outputText = "Error: " + err
        })
    }

    ColumnLayout {
        width: parent.width
        spacing: 10

        GLabel {
            Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone
            font.pixelSize: Theme.small; color: Theme.fgSecondary
            text: repo ? ("Repository: " + repo.uri + "  (credentials loaded automatically)") : ""
        }

        // Quick preset commands
        Flow {
            Layout.fillWidth: true; spacing: 6
            Repeater {
                model: ["snapshots", "stats", "check", "list locks", "key list", "cat config"]
                PushButton {
                    required property string modelData
                    text: modelData
                    enabled: !sh.running
                    onClicked: sh.runCmd(modelData)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true; spacing: 8
            GLabel { text: "restic"; font.family: Theme.mono; font.weight: Font.DemiBold; color: Theme.accent }
            GField {
                id: cmdField; Layout.fillWidth: true
                placeholderText: "e.g. diff <snap1> <snap2>, find *.pdf, snapshots --compact"
                onAccepted: sh.runCmd()
            }
            PushButton { text: sh.running ? "Running…" : "Run"; primary: true; enabled: !sh.running; onClicked: sh.runCmd() }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 300
            radius: Theme.radius
            color: Theme.window
            border.color: Theme.separator
            clip: true

            Flickable {
                id: outFlick
                anchors.fill: parent; anchors.margins: 8
                contentWidth: width
                contentHeight: outEdit.implicitHeight
                clip: true
                ScrollBar.vertical: GScrollBar {}
                KineticWheel { flickable: outFlick }
                TextEdit {
                    id: outEdit
                    width: outFlick.width
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                    font.family: Theme.mono
                    font.pixelSize: Theme.small
                    color: sh.exitCode === 0 ? Theme.fg : Theme.danger
                    renderType: Text.NativeRendering
                    text: sh.outputText || "Pick a preset command above or type any restic arguments and press Run."
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true; spacing: 8
            BusyDots { visible: sh.running; running: sh.running }
            Item { Layout.fillWidth: true }
            PushButton { text: "Copy Output"; enabled: sh.outputText !== ""; onClicked: { sh.win.cn.copyText(sh.outputText); sh.win.toast.show("Copied console output") } }
            PushButton { text: "Close"; onClicked: sh.close() }
        }
    }
}
