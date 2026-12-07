// WizardScreen: Bluetooth pairing wizard entry.
// Presents a prompt to turn on Zowi before pairing.
import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

ScreenTemplate {
    id: wizard
    screenName: "WizardScreen"

    title: tr("welcome")
    subtitle: tr("turn_on_hint")

    signal startClicked()
    signal dismissed()

    showStatusBar: false

    property bool _pendingStart: false
    property bool _transportChoiceActive: false
    property int chosenTransport: Robot.TransportBluetooth

    function tr(source) { return Translator.translate("WizardScreen.qml", source) }

    function chooseTransport(transport) {
        _transportChoiceActive = false
        chosenTransport = transport
        if (transport === Robot.TransportUsb) {
            Robot.setTransportPreference(Robot.TransportUsb)
        } else {
            Robot.setTransportPreference(Robot.TransportBluetooth)
        }
        wizard.startClicked()
    }

    Timer {
        id: usbWarnTimer
        interval: 3000
        onTriggered: {
            if (wizard._pendingStart) {
                wizard._pendingStart = false
                wizard.startClicked()
            }
        }
    }

    Timer {
        id: noTransportTimer
        interval: 3000
        onTriggered: wizard.dismissed()
    }

    footer: MessageBar {
        id: usbWarnBar
        duration: 3000
        textColor: Theme.primary
    }

    Item {
        id: transportChoiceOverlay
        anchors.fill: parent
        visible: wizard._transportChoiceActive
        z: 120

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
            width: Math.min(parent.width - 48, 420)
            height: choiceColumn.height + 32
            radius: 12
            color: Theme.bgDialog
            border.color: Theme.primary
            border.width: 2

            Column {
                id: choiceColumn
                anchors.centerIn: parent
                width: parent.width - 32
                spacing: 18

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: tr("transport_choice_title")
                    color: Theme.primary
                    font.pixelSize: 15
                    font.bold: true
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 16

                    HandButton {
                        width: 150
                        height: 50
                        text: Config.btn("📶", tr("transport_bt"))
                        background: Rectangle {
                            radius: 10
                            color: Theme.primary
                        }
                        contentItem: Text {
                            text: parent.text
                            font.pixelSize: 14
                            font.bold: true
                            color: Theme.warningText
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: chooseTransport(Robot.TransportBluetooth)
                    }

                    HandButton {
                        width: 150
                        height: 50
                        text: Config.btn("🔌", tr("transport_usb"))
                        background: Rectangle {
                            radius: 10
                            color: Theme.warningText
                        }
                        contentItem: Text {
                            text: parent.text
                            font.pixelSize: 14
                            font.bold: true
                            color: Theme.textOnWarning
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: chooseTransport(Robot.TransportUsb)
                    }
                }

                HandButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 120
                    height: 40
                    text: Config.btn("✖️", tr("cancel"))
                    background: Rectangle {
                        radius: 8
                        color: "transparent"
                        border.color: Theme.primary
                        border.width: 1
                    }
                    contentItem: Text {
                        text: parent.text
                        font.pixelSize: 12
                        font.bold: true
                        color: Theme.primary
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: wizard._transportChoiceActive = false
                }
            }
        }
    }

    Column {
        anchors.centerIn: parent
        spacing: 20

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: Config.get("welcome_image")
            sourceSize.height: 200
            fillMode: Image.PreserveAspectFit
        }

        Item { width: 1; height: 10 }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 20

            HandButton {
                id: startButton
                implicitWidth: 200
                height: 56
                text: Config.btn("💡", tr("already_on"))

                contentItem: Text {
                    text: parent.text
                    font.pixelSize: 16
                    font.bold: true
                    color: Theme.textInverse
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    radius: 28
                    color: startButton.pressed ? Theme.accentPressed : Theme.accent
                }

                onClicked: {
                    if (!Robot.bluetoothAvailable && !Robot.usbAvailable) {
                        usbWarnBar.textColor = Theme.warningText
                        usbWarnBar.show(tr("no_transport_error"), Theme.error)
                        noTransportTimer.restart()
                        return
                    }
                    if (Robot.bluetoothAvailable && Robot.usbAvailable) {
                        wizard._transportChoiceActive = true
                        return
                    }
                    if (Robot.usbZowiConfirmed && Robot.bluetoothAvailable) {
                        usbWarnBar.textColor = Theme.primary
                        usbWarnBar.show(tr("usb_recommend_disconnect"), Theme.warningText)
                        wizard._pendingStart = true
                        usbWarnTimer.restart()
                    } else {
                        wizard.startClicked()
                    }
                }
            }

            HandButton {
                id: notReadyButton
                implicitWidth: 200
                height: 56
                text: Config.btn("❓", tr("no_zowi"))

                contentItem: Text {
                    text: parent.text
                    font.pixelSize: 14
                    font.bold: true
                    color: Theme.primary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    opacity: 0.8
                }

                background: Rectangle {
                    radius: 28
                    color: "transparent"
                    border.color: Theme.primary
                    border.width: 2
                    opacity: 0.5
                }

                onClicked: wizard.dismissed()
            }
        }
    }
}
