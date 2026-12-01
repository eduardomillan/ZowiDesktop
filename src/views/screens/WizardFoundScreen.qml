// WizardFoundScreen: shown after the user selects a Zowi device.
// Displays an image, pairing instructions, and a single pair button.
import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

ScreenTemplate {
    id: wizardFound
    screenName: "WizardFoundScreen"

    title: tr("title")
    subtitle: wizardFound.usbMode ? tr("subtitle_usb") : tr("subtitle")

    property string pairingCode: Config.get("pairing_code") || "1234"
    property bool pairingAttempt: false
    property bool pairingDone: false
    readonly property string selectedAddress: Session.loadActiveZowiDeviceAddress()
    readonly property string selectedName: Session.loadActiveZowiName()
    // When true the pair button connects over USB instead of Bluetooth SPP,
    // skipping the Bluetooth pairing step (used when only USB is available).
    property bool usbMode: false

    showBackButton: !pairingAttempt
    showStatusBar: false

    signal paired()

    function tr(source) { return Translator.translate("WizardFoundScreen.qml", source) }

    Timer {
        id: pairingTimer
        interval: 10000
        onTriggered: {
            if (wizardFound.pairingAttempt) {
                wizardFound.pairingAttempt = false
                errorText.visible = true
            }
        }
    }

    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 600)
        spacing: 12

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width
            height: Math.max(50, Math.min(180, parent.parent.height - (deviceIdentity.visible ? 155 : 100)))
            source: Config.get("zowi_found_image")
            fillMode: Image.PreserveAspectFit
        }

        Rectangle {
            id: deviceIdentity
            objectName: "selectedBluetoothDevice"
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(parent.width, 360)
            height: 56
            radius: 14
            color: "#dff3ea"
            visible: !wizardFound.usbMode && wizardFound.selectedAddress !== ""

            Column {
                anchors.centerIn: parent
                width: parent.width - 20
                spacing: 2
                Text {
                    objectName: "selectedBluetoothName"
                    width: parent.width
                    text: wizardFound.selectedName
                    color: Config.get("color_primary") || "#2d5a2d"
                    font.pixelSize: 16
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                }
                Text {
                    objectName: "selectedBluetoothMac"
                    width: parent.width
                    text: "MAC: " + wizardFound.selectedAddress.slice(-8)
                    color: Config.get("color_primary") || "#2d5a2d"
                    opacity: 0.75
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }

        HandButton {
            id: pairButton
            anchors.horizontalCenter: parent.horizontalCenter
            implicitWidth: 260
            height: 56
            text: wizardFound.usbMode ? tr("pair_usb_button") : tr("pair_button").arg(wizardFound.pairingCode)

            contentItem: Text {
                text: parent.text
                font.pixelSize: 16
                font.bold: true
                color: "#ffffff"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: 28
                color: !pairButton.enabled ? "#999999" : (pairButton.pressed ? Config.get("color_accent_pressed") || "#17736c" : Config.get("color_accent") || "#21a69b")
            }

            enabled: !wizardFound.pairingAttempt

            onClicked: {
                if (Robot.connected) {
                    wizardFound.paired()
                    return
                }
                if (wizardFound.usbMode) {
                    wizardFound.pairingAttempt = true
                    errorText.visible = false
                    pairingTimer.restart()
                    Robot.connectUsb()
                    return
                }
                var addr = Session.loadActiveZowiDeviceAddress()
                if (addr) {
                    wizardFound.pairingAttempt = true
                    errorText.visible = false
                    pairingTimer.restart()
                    Robot.connectToDevice(addr)
                }
            }
        }

        Text {
            id: errorText
            anchors.horizontalCenter: parent.horizontalCenter
            text: tr("connect_error")
            color: Config.get("color_danger") || "#e74c3c"
            font.pixelSize: 13
            visible: false
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            width: pairButton.implicitWidth
        }
    }

    Connections {
        target: Robot

        function onConnectionChanged() {
            if (wizardFound.pairingDone) return
            if (Robot.connected) {
                pairingTimer.stop()
                wizardFound.pairingAttempt = false
                wizardFound.pairingDone = true
                wizardFound.paired()
            } else if (wizardFound.pairingAttempt) {
                pairingTimer.stop()
                wizardFound.pairingAttempt = false
                errorText.visible = true
            }
        }

        function onErrorOccurred(message) {
            if (wizardFound.pairingDone) return
            if (wizardFound.pairingAttempt) {
                pairingTimer.stop()
                wizardFound.pairingAttempt = false
                errorText.visible = true
            }
        }
    }
}
