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
            color: Theme.bgSoft

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 18

                Rectangle {
                    Layout.preferredWidth: Math.min(145, parent.width * 0.3)
                    Layout.fillHeight: true
                    radius: 14
                    color: Theme.highlight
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
                        color: Theme.primary
                        font.pixelSize: 20
                        font.bold: true
                        wrapMode: Text.WordWrap
                    }

                    Text {
                        Layout.fillWidth: true
                        text: devicesModel.count > 0 ? tr("hero_found_hint")
                              : Robot.scanning ? tr("hero_searching_hint")
                              : searchError ? tr("search_error_hint") : tr("empty_hint")
                        color: Theme.primary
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
                    color: deviceButton.down ? Theme.bgPressed
                           : deviceButton.hovered ? Theme.bgHover : Theme.surface
                    border.color: Theme.border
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
                        color: Theme.primary
                        font.pixelSize: 15
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Text {
                        text: address ? "MAC: " + address : ""
                        color: Theme.primary
                        opacity: 0.7
                        font.pixelSize: 12
                    }
                    Text {
                        text: "\u203a"
                        color: Theme.accent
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
            text: Config.btn(Robot.scanning ? "⏹️" : "🔄", Robot.scanning ? tr("stop_search") : tr("search_again"))

            contentItem: Text {
                id: buttonLabel
                text: scanButton.text
                color: Theme.textInverse
                font.bold: true
                font.pixelSize: 14
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: 22
                color: scanButton.pressed ? Theme.accentPressed
                                         : Theme.accent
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
            // Only while this screen is the one in use, and never an empty address:
            // saving "" here erased the registration (TB22).
            if (!Robot.connected || scan.StackView.status !== StackView.Active) return
            var addr = Robot.deviceAddress
            if (addr && addr !== "")
                Session.saveActiveZowiDeviceAddress(addr)
        }
    }

    StackView.onActivated: scan.startSearch()
    StackView.onDeactivated: {
        searchStarted = false
        Robot.stopScan()
    }
}
