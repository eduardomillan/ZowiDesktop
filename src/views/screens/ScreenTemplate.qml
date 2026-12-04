// ScreenTemplate: shared layout providing StatusBar + centered title/subtitle
// header + optional corner navigation buttons + a flexible content area.
// Screens set title/subtitle and place their content as children.
import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

Rectangle {
    
    id: root
    property string screenName: ""

    color: Config.get("color_bg_app") || "#f4f9f4"

    property alias title: titleText.text
    property alias subtitle: subtitleText.text
    property alias titleLabel: titleText
    property alias subtitleLabel: subtitleText
    property bool showBackButton: false
    // When true, the top back button emits backIntercepted() instead of backClicked(),
    // so the screen can handle it (e.g. go back one step) and emit backClicked() itself.
    property bool interceptBack: false
    property bool showRightButton: false
    property bool showDisconnectButton: false
    property bool showStatusBar: true
    property real footerHeight: 0
    property real contentTopMargin: 30
    property bool debugBorders: false
    property url rightButtonSource: ""
    // A disabled right button is greyed out and shows `rightButtonToolTip` on hover.
    property bool rightButtonEnabled: true
    property string rightButtonToolTip: ""

    property alias leftButton: leftBtn
    property alias rightButton: rightBtn

    signal backClicked()
    signal backIntercepted()
    signal rightClicked()
    signal disconnectClicked()

    default property alias content: contentArea.data

    property alias footer: footerArea.data

    // Optional top-right corner area (below the StatusBar, outside the clipped
    // contentArea). Screens that need corner icon buttons (help, ranking,
    // achievements, …) assign a Row here, mirroring the footer pattern.
    property alias corner: cornerRow.data

    function tr(source) { return Translator.translate("ScreenTemplate.qml", source) }

    StatusBar {
        id: statusBar
        visible: root.showStatusBar
        height: root.showStatusBar ? statusBar.barHeight : 0
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            topMargin: 5
        }
    }

    HandButton {
        id: leftBtn
        visible: root.showBackButton
        width: 88
        height: 88
        anchors {
            top: statusBar.bottom
            left: parent.left
            margins: 12
        }

        contentItem: Image {
            source: "qrc:/images/android/back_button.png"
            sourceSize.width: 56
            sourceSize.height: 56
            fillMode: Image.PreserveAspectFit
        }

        background: Rectangle {
            radius: 44
            color: leftBtn.pressed ? Config.get("color_bg_hover") || "#e0f0e0" : "transparent"
        }

        onClicked: root.interceptBack ? root.backIntercepted() : root.backClicked()
    }

    HandButton {
        id: rightBtn
        visible: root.showRightButton
        enabled: root.rightButtonEnabled
        opacity: root.rightButtonEnabled ? 1.0 : 0.4
        width: 88
        height: 88
        anchors {
            top: statusBar.bottom
            right: parent.right
            margins: 12
        }

        contentItem: Image {
            source: root.rightButtonSource
            sourceSize.width: 56
            sourceSize.height: 56
            fillMode: Image.PreserveAspectFit
        }

        background: Rectangle {
            radius: 44
            color: rightBtn.pressed ? Config.get("color_bg_hover") || "#e0f0e0" : "transparent"
        }

        onClicked: root.rightClicked()
    }

    // A disabled Button gets no hover, so this sits over it to show the tooltip
    // (and the "not allowed" cursor) while the right button is disabled.
    MouseArea {
        id: rightBtnHint
        anchors.fill: rightBtn
        visible: root.showRightButton && !root.rightButtonEnabled
        hoverEnabled: true
        acceptedButtons: Qt.NoButton
        cursorShape: Qt.ForbiddenCursor
        ToolTip.visible: containsMouse && root.rightButtonToolTip.length > 0
        ToolTip.text: root.rightButtonToolTip
        ToolTip.delay: 300
    }

    HandButton {
        id: disconnectBtn
        visible: root.showDisconnectButton && Robot.connected
        implicitWidth: 100
        height: 32
        anchors {
            top: statusBar.bottom
            right: parent.right
            margins: 12
        }

        text: root.tr("disconnect")

        contentItem: Text {
            text: parent.text
            color: "#ffffff"
            font.bold: true
            font.pixelSize: 11
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        background: Rectangle {
            radius: 16
            color: disconnectBtn.pressed ? Config.get("color_error") || "#c0392b" : Config.get("color_danger") || "#e74c3c"
        }

        onClicked: root.disconnectClicked()
    }

    // Top-right corner slot for screens (hidden when empty): sits below the
    // StatusBar, same band as the back/disconnect buttons, so it is never
    // clipped by contentArea. `implicitWidth` (notifyable when children are
    // added) is used instead of `data.length` — `data` is a non-NOTIFYable
    // default property, which would emit a binding warning on every load.
    Row {
        id: cornerRow
        anchors {
            top: statusBar.bottom
            right: parent.right
            margins: 12
        }
        spacing: 8
        visible: cornerRow.implicitWidth > 0
    }

    Column {
        id: header
        anchors {
            top: statusBar.bottom
            horizontalCenter: parent.horizontalCenter
        }
        topPadding: 30
        spacing: 10

        Text {
            id: titleText
            color: Config.get("color_primary") || "#2d5a2d"
            font.pixelSize: 36
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            id: subtitleText
            color: Config.get("color_primary") || "#2d5a2d"
            font.pixelSize: 16
            opacity: 0.8
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
    }

    Item {
        id: contentArea
        anchors {
            top: header.bottom
            left: parent.left
            right: parent.right
bottom: footerArea.top
                topMargin: root.contentTopMargin
        }
        clip: true
    }

    Item {
        id: footerArea
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        height: root.footerHeight
    }
}
