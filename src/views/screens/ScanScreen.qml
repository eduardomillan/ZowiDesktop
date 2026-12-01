// Bluetooth discovery during registration.
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "../components"

ScreenTemplate {
    id: scan
    screenName: "ScanScreen"

    title: Robot.scanning ? tr("searching_title")
           : devicesModel.count > 0 ? tr("choose_title")
           : searchError ? tr("search_error_title") : tr("empty_title")
    subtitle: Robot.scanning ? tr("searching_subtitle")
              : devicesModel.count > 0 ? tr("choose_subtitle")
              : searchError ? tr("search_error_hint") : tr("empty_hint")
    titleLabel.width: Math.max(180, scan.width - 210)
    titleLabel.anchors.horizontalCenter: titleLabel.parent.horizontalCenter
    titleLabel.fontSizeMode: Text.Fit
    titleLabel.minimumPixelSize: 18
    subtitleLabel.width: Math.max(180, scan.width - 40)
    contentTopMargin: 16
    showBackButton: true
    showDisconnectButton: true
    showStatusBar: false

    onBackClicked: scan.back()
    onDisconnectClicked: Robot.disconnectFromDevice()

    signal deviceSelected(string name, string address)
    signal back()

    property bool scanOnStart: true
    property string macPrefix: Config.get("zowi_mac_prefix")
    property bool searchStarted: false
    property bool searchError: false

    function tr(source) { return Translator.translate("ScanScreen.qml", source) }

    function startSearch() {
        devicesModel.clear()
        searchError = false
        searchStarted = true
        Robot.startScan()
    }

    ListModel { id: devicesModel }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        anchors.bottomMargin: 12
        spacing: 12

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Math.min(parent.width, 700)
            Layout.preferredHeight: Math.min(142, Math.max(100, parent.height * 0.32))
            radius: 18
            color: "#dff3ea"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 18

                Rectangle {
                    Layout.preferredWidth: Math.min(145, parent.width * 0.3)
                    Layout.fillHeight: true
                    radius: 14
                    color: "#ffda00"
                    clip: true

                    Image {
                        anchors.fill: parent
                        source: Config.get("zowi_found_image")
                        fillMode: Image.PreserveAspectCrop
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 5

                    Text {
                        Layout.fillWidth: true
                        text: devicesModel.count > 0 ? tr("hero_found")
                              : Robot.scanning ? tr("hero_searching") : tr("hero_retry")
                        color: Config.get("color_primary") || "#2d5a2d"
                        font.pixelSize: 20
                        font.bold: true
                        wrapMode: Text.WordWrap
                    }

                    Text {
                        Layout.fillWidth: true
                        text: devicesModel.count > 0 ? tr("hero_found_hint")
                              : Robot.scanning ? tr("hero_searching_hint")
                              : searchError ? tr("search_error_hint") : tr("empty_hint")
                        color: Config.get("color_primary") || "#2d5a2d"
                        opacity: 0.75
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        ListView {
            id: deviceList
            objectName: "scanDeviceList"
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Math.min(parent.width, 700)
            Layout.fillHeight: true
            visible: devicesModel.count > 0
            clip: true
            model: devicesModel
            spacing: 6

            delegate: HandButton {
                id: deviceButton
                width: deviceList.width
                height: 54
                Accessible.name: deviceName + " " + address
                ToolTip.visible: hovered && !!address
                ToolTip.text: address || ""
                ToolTip.delay: 500

                background: Rectangle {
                    radius: 15
                    color: deviceButton.down ? "#d9eee8"
                           : deviceButton.hovered ? "#eaf5ea" : "#ffffff"
                    border.color: "#dcebe1"
                }

                contentItem: RowLayout {
                    spacing: 12
                    Image {
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 34
                        source: "qrc:/images/android/zowi_connected_icon.png"
                        fillMode: Image.PreserveAspectFit
                    }
                    Text {
                        Layout.fillWidth: true
                        text: deviceName
                        color: Config.get("color_primary") || "#2d5a2d"
                        font.pixelSize: 15
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Text {
                        text: address ? "MAC: " + address.slice(-8) : ""
                        color: Config.get("color_primary") || "#2d5a2d"
                        opacity: 0.7
                        font.pixelSize: 12
                    }
                    Text {
                        text: "\u203a"
                        color: Config.get("color_accent") || "#21a69b"
                        font.pixelSize: 22
                    }
                }

                onClicked: {
                    Robot.stopScan()
                    Session.saveActiveZowiDeviceAddress(address)
                    Session.saveActiveZowiName(deviceName)
                    scan.deviceSelected(deviceName, address)
                }
            }

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }
        }

        Item {
            Layout.fillHeight: true
            Layout.fillWidth: true
            visible: devicesModel.count === 0

            BusyIndicator {
                anchors.centerIn: parent
                running: Robot.scanning
                visible: running
            }
        }

        HandButton {
            id: scanButton
            objectName: "scanAgainButton"
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: Math.max(160, buttonLabel.implicitWidth + 32)
            implicitHeight: 44
            visible: scan.searchStarted && ((!Robot.scanning && devicesModel.count === 0)
                     || Config.get("button_scan_visible") === "true")
            text: Robot.scanning ? tr("stop_search") : tr("search_again")

            contentItem: Text {
                id: buttonLabel
                text: scanButton.text
                color: "#ffffff"
                font.bold: true
                font.pixelSize: 14
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: 22
                color: scanButton.pressed ? Config.get("color_accent_pressed") || "#17736c"
                                         : Config.get("color_accent") || "#21a69b"
            }

            onClicked: {
                if (Robot.scanning)
                    Robot.stopScan()
                else
                    scan.startSearch()
            }
        }
    }

    Connections {
        target: Robot

        function onDeviceDiscovered(name, address) {
            if (!scan.searchStarted) return
            for (var i = 0; i < devicesModel.count; i++) {
                if (devicesModel.get(i).address === address)
                    return
            }

            var nameMatch = name.toLowerCase().indexOf("zowi") !== -1
            var macMatch = macPrefix !== "" &&
                           address.toUpperCase().indexOf(macPrefix.toUpperCase()) === 0
            if (nameMatch || macMatch)
                devicesModel.append({ deviceName: name, address: address })
        }

        function onErrorOccurred(message) {
            if (scan.searchStarted && Robot.scanning)
                scan.searchError = true
        }

        function onConnectionChanged() {
            if (Robot.connected)
                Session.saveActiveZowiDeviceAddress(Robot.deviceAddress)
        }
    }

    StackView.onActivated: scan.startSearch()
    StackView.onDeactivated: {
        searchStarted = false
        Robot.stopScan()
    }
}
