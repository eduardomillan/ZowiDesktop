import QtQuick 2.15
import QtQuick.Controls 2.15

// Generic in-window confirmation modal, styled like the low-battery
// confirmation of FirmwareInstallOverlay (warning-yellow panel, dark-green
// border). In-window on purpose (no window-type popup: Wayland). While active a
// scrim swallows every click behind it. The host owns the text:
//
//   ConfirmOverlay {
//       anchors.fill: parent
//       active: askingSomething
//       titleText: tr("…"); confirmText: tr("confirm"); cancelText: tr("cancel")
//       onConfirmed: …
//       onCancelled: …
//   }
Item {
    id: root
    visible: root.active
    z: 100

    property bool active: false
    property string titleText: ""
    property string confirmText: ""
    property string cancelText: ""

    signal confirmed()
    signal cancelled()

    function _close(accepted) {
        root.active = false
        if (accepted) root.confirmed()
        else root.cancelled()
    }

    // Scrim: dims the screen and blocks clicks behind the dialog.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.AllButtons
        onClicked: {}
        Rectangle {
            anchors.fill: parent
            color: "#000000"
            opacity: 0.25
        }
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 360)
        height: confirmColumn.height + 36
        radius: 12
        color: "#fdfbe7"
        border.color: Config.get("color_primary") || "#2d5a2d"
        border.width: 2

        Column {
            id: confirmColumn
            anchors.centerIn: parent
            width: parent.width - 36
            spacing: 14

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: root.titleText
                color: Config.get("color_primary") || "#2d5a2d"
                font.pixelSize: 14
                font.bold: true
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 16

                HandButton {
                    text: root.confirmText
                    background: Rectangle {
                        color: Config.get("color_accent") || "#21a69b"
                        radius: 6
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#ffffff"
                        font.pixelSize: 13
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: root._close(true)
                }

                HandButton {
                    text: root.cancelText
                    background: Rectangle {
                        color: Config.get("color_danger") || "#e74c3c"
                        radius: 6
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#ffffff"
                        font.pixelSize: 13
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: root._close(false)
                }
            }
        }
    }

    Keys.onEscapePressed: root._close(false)
}
