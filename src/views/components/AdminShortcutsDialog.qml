import QtQuick 2.15
import QtQuick.Controls 2.15

// Administration shortcuts (TN22): the three run-time switches of the Ctrl+Shift
// keys as checkboxes (label on the left, box on the right), for touch screens and
// mice. The status bar opens it with ten quick clicks on the MAC chip, only when
// `achievements_allow_shortcuts` is on. Same in-window style as ConfirmOverlay (no
// window-type popup: Wayland), colours from the theme; the scrim blocks the screen
// behind it. Escape closes it.
Item {
    id: root
    visible: root.active
    z: 100
    focus: root.active

    property bool active: false

    function tr(source) { return Translator.translate("StatusBar.qml", source) }

    Keys.onEscapePressed: root.active = false

    // Scrim: dims the screen and blocks clicks behind the dialog.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.AllButtons
        onClicked: {}
        Rectangle {
            anchors.fill: parent
            color: Theme.scrim
            opacity: 0.25
        }
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.round(Math.min(parent.width * 0.9, 460))
        height: adminColumn.height + 48
        radius: 20
        color: Theme.surface
        border.color: Theme.accent
        border.width: 2

        Column {
            id: adminColumn
            anchors.centerIn: parent
            width: parent.width - 48
            spacing: 12

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: root.tr("admin_title")
                color: Theme.primary
                font.pixelSize: 18
                font.bold: true
            }

            // Checkbox row: the label on the left, the box on the right. A click
            // anywhere on the row flips the switch.
            Rectangle {
                width: parent.width
                height: 46
                radius: 10
                color: Theme.surface
                border.color: Theme.accent
                border.width: 1

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 14
                    anchors.right: adminLockBox.left
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    wrapMode: Text.WordWrap
                    text: root.tr("admin_lock")
                    color: Theme.primary
                    font.pixelSize: 15
                }
                Rectangle {
                    id: adminLockBox
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    width: 26
                    height: 26
                    radius: 4
                    color: Theme.surface
                    border.color: Theme.accent
                    border.width: 2
                    Rectangle {
                        anchors.centerIn: parent
                        width: 14
                        height: 14
                        radius: 2
                        color: Theme.accent
                        visible: Achievements.lockContent
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Achievements.toggleLockContent()
                }
            }

            Rectangle {
                width: parent.width
                height: 46
                radius: 10
                color: Theme.surface
                border.color: Theme.accent
                border.width: 1

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 14
                    anchors.right: adminLayerBox.left
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    wrapMode: Text.WordWrap
                    text: root.tr("admin_layer")
                    color: Theme.primary
                    font.pixelSize: 15
                }
                Rectangle {
                    id: adminLayerBox
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    width: 26
                    height: 26
                    radius: 4
                    color: Theme.surface
                    border.color: Theme.accent
                    border.width: 2
                    Rectangle {
                        anchors.centerIn: parent
                        width: 14
                        height: 14
                        radius: 2
                        color: Theme.accent
                        visible: Achievements.enabled
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Achievements.toggleEnabled()
                }
            }

            Rectangle {
                width: parent.width
                height: 46
                radius: 10
                color: Theme.surface
                border.color: Theme.accent
                border.width: 1

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 14
                    anchors.right: adminQuizBox.left
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    wrapMode: Text.WordWrap
                    text: root.tr("admin_quiz")
                    color: Theme.primary
                    font.pixelSize: 15
                }
                Rectangle {
                    id: adminQuizBox
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    width: 26
                    height: 26
                    radius: 4
                    color: Theme.surface
                    border.color: Theme.accent
                    border.width: 2
                    Rectangle {
                        anchors.centerIn: parent
                        width: 14
                        height: 14
                        radius: 2
                        color: Theme.accent
                        visible: Projects.quizBlocking
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Projects.toggleQuizBlocking()
                }
            }

            Item {
                width: parent.width
                height: 46
                HandButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 150
                    height: 46
                    text: root.tr("admin_close")
                    background: Rectangle {
                        color: Theme.accent
                        radius: height / 2
                    }
                    contentItem: Text {
                        text: parent.text
                        color: Theme.textInverse
                        font.pixelSize: 15
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: root.active = false
                }
            }
        }
    }
}
