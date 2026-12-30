import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Operation details & full log viewer sheet.
Sheet {
    id: sh
    property var win
    property var op: null

    title: op ? (op.kind.charAt(0).toUpperCase() + op.kind.slice(1) + " #" + op.id + " — " + op.status) : "Operation Details"
    width: Math.min(parent ? parent.width - 40 : 660, Math.round(620 * Theme.pt))

    function openFor(record) {
        op = record
        open()
    }

    ColumnLayout {
        width: parent.width
        spacing: 10

        RowLayout {
            Layout.fillWidth: true; spacing: 12
            Rectangle { width: 10; height: 10; radius: 5; color: sh.op ? Theme.statusColor(sh.op.status) : Theme.fgTertiary }
            GLabel {
                Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.weight: Font.DemiBold
                text: sh.op ? ((sh.op.plan_id ? sh.win.planName(sh.op.plan_id) : sh.win.repoName(sh.op.repo_id)) + "  ·  " + sh.op.trigger) : ""
            }
            GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: sh.op ? (Theme.fmtDateTime(sh.op.started_at) + " (" + Theme.fmtDuration(sh.op.started_at, sh.op.finished_at) + ")") : "" }
        }

        RowLayout {
            visible: sh.op && sh.op.kind === "backup"
            Layout.fillWidth: true; spacing: 12
            GLabel { Layout.fillWidth: true; wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary; text: sh.op ? ("New: " + sh.op.files_new + "  ·  Changed: " + sh.op.files_changed + "  ·  Unmodified: " + sh.op.files_unmodified) : "" }
            GLabel { wrapMode: Text.Wrap; elide: Text.ElideNone; font.pixelSize: Theme.small; font.weight: Font.DemiBold; text: sh.op ? ("Added: " + Theme.fmtBytes(sh.op.bytes_added) + (sh.op.snapshot_id ? "  ·  " + sh.op.snapshot_id.slice(0, 8) : "")) : "" }
        }

        Rectangle {
            visible: sh.op && sh.op.error_message !== ""
            Layout.fillWidth: true
            implicitHeight: errLbl.implicitHeight + 16
            radius: Theme.radius
            color: Qt.rgba(Theme.danger.r, Theme.danger.g, Theme.danger.b, 0.14)
            GLabel { id: errLbl; anchors.fill: parent; anchors.margins: 8; wrapMode: Text.WordWrap; elide: Text.ElideNone; color: Theme.danger; text: sh.op ? sh.op.error_message : "" }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 260
            radius: Theme.radius
            color: Theme.window
            border.color: Theme.separator
            clip: true

            Flickable {
                id: lf
                anchors.fill: parent; anchors.margins: 8
                contentWidth: width; contentHeight: logEdit.implicitHeight; clip: true
                ScrollBar.vertical: GScrollBar {}
                KineticWheel { flickable: lf }
                TextEdit {
                    id: logEdit
                    width: lf.width
                    readOnly: true; selectByMouse: true; wrapMode: TextEdit.Wrap
                    font.family: Theme.mono; font.pixelSize: Theme.small; color: Theme.fg
                    renderType: Text.NativeRendering
                    text: (sh.op && sh.op.log_text) ? sh.op.log_text : "(No output captured)"
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true; spacing: 8
            PushButton {
                visible: !!(sh.op && sh.op.status !== "running")
                text: "Dismiss Entry"
                destructive: true
                tip: "Remove this entry from activity history"
                onClicked: { const id = sh.op.id; sh.close(); sh.win.deleteOperation(id) }
            }
            Item { Layout.fillWidth: true }
            PushButton { text: "Copy Log"; enabled: !!(sh.op && sh.op.log_text); onClicked: { sh.win.cn.copyText(sh.op.log_text); sh.win.toast.show("Log copied") } }
            PushButton { text: "Close"; primary: true; onClicked: sh.close() }
        }
    }
}
