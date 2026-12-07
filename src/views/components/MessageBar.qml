import QtQuick 2.15
import QtQuick.Controls 2.15

Rectangle {
    id: root
    visible: false
    opacity: 0

    anchors {
        left: parent.left
        right: parent.right
        bottom: parent.bottom
    }
    height: 40
    color: Theme.accentPressed

    property alias message: msgText.text
    property color textColor: Theme.warningText
    property int duration: 2000
    property color _fg: textColor

    signal dismissed()

    Text {
        id: msgText
        anchors.centerIn: parent
        color: root._fg
        font.pixelSize: 13
        font.bold: true
    }

    // `fg` (optional) overrides the text color for this message only.
    function show(text, bg, fg) {
        msgText.text = text || ""
        root._fg = (fg !== undefined) ? fg : root.textColor
        if (msgText.text === "") return
        root.color = (bg !== undefined) ? bg : Theme.accentPressed
        root.visible = true
        root.opacity = 1
        hideTimer.restart()
    }

    Timer {
        id: hideTimer
        interval: root.duration
        onTriggered: fadeOut.start()
    }

    NumberAnimation {
        id: fadeOut
        target: root
        property: "opacity"
        to: 0
        duration: 300
        onFinished: {
            root.visible = false
            msgText.text = ""
            root.dismissed()
        }
    }
}
