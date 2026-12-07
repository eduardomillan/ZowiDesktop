import QtQuick 2.15
import QtQuick.Controls 2.15

// Shared firmware-install overlay: progress box (Phase 2) + low-battery
// confirmation dialog (Phase 3) for ANY firmware flash. The host screen owns
// the state (`active`, `progress`, `batteryLow` fed from Robot's restore
// signals) and the finished-feedback (MessageBar); this component only renders
// the visual shell and routes the dialog buttons back to Robot, exactly like
// the restore flow in SettingsScreen.

Item {
    id: root
    visible: root.active

    // Host-driven state (see SettingsScreen / ProjectScreen Connections).
    property bool active: false
    property int progress: 0
    property bool batteryLow: false

    // Localized text supplied by the host (Translator is per-screen context).
    property string progressText: ""   // e.g. "Alarm %1%"
    property string titleText: ""      // low-battery confirmation title
    property string confirmText: ""
    property string cancelText: ""

    // Progress (Phase 2): occupies the same bottom position as the MessageBar
    // while a firmware restore runs, covering it (z above). The status text
    // (yellow) sits above the progress bar.
    Rectangle {
        id: progressBox
        visible: root.active && !root.batteryLow
        z: 1
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        height: 56
        color: Theme.accentPressed

        Text {
            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
                topMargin: 6
            }
            horizontalAlignment: Text.AlignHCenter
            text: root.progressText.length ? root.progressText.arg(root.progress) : ""
            color: Theme.warningText
            font.pixelSize: 15
            font.bold: true
        }

        Rectangle {
            anchors {
                left: parent.left
                right: parent.right
                leftMargin: 40
                rightMargin: 40
                bottom: parent.bottom
                bottomMargin: 10
            }
            height: 10
            radius: 5
            color: Theme.accentDark

            Rectangle {
                anchors {
                    left: parent.left
                    top: parent.top
                    bottom: parent.bottom
                }
                width: Math.max(2, parent.width * (root.progress / 100.0))
                radius: 5
                color: Theme.accent
            }
        }
    }

    // Phase 3: low-battery confirmation dialog shown over the progress bar while
    // the restore waits for the user's decision. Styled to match the app theme:
    // light app background, a warning-yellow panel with a dark-green border.
    Rectangle {
        id: batteryDialog
        visible: root.batteryLow
        anchors.fill: parent
        color: "transparent"

        Rectangle {
            anchors.centerIn: parent
            width: Math.round(Math.min(parent.width * 0.9, 440))
            height: confirmColumn.height + 48
            radius: 20
            color: Theme.surface
            border.color: Theme.accent
            border.width: 2

            Column {
                id: confirmColumn
                anchors.centerIn: parent
                width: parent.width - 48
                spacing: 14

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.titleText
                    color: Theme.primary
                    font.pixelSize: 16
                    font.bold: true
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 12

                    HandButton {
                        width: 150
                        height: 46
                        text: Config.btn("✅", root.confirmText)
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
                        onClicked: {
                            root.batteryLow = false
                            Robot.confirmRestoreBattery(true)
                        }
                    }

                    HandButton {
                        width: 150
                        height: 46
                        text: Config.btn("✖️", root.cancelText)
                        background: Rectangle {
                            color: Theme.danger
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
                        onClicked: {
                            root.batteryLow = false
                            Robot.confirmRestoreBattery(false)
                        }
                    }
                }
            }
        }
    }
}