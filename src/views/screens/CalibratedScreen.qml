// CalibratedScreen: celebration shown after a calibration is saved.
// Zowi (the image) plays one random animation, the robot plays one random
// happy gesture, confetti falls, and after `closeDelay` ms (or on a tap) the
// screen emits finished() so the caller can go back to where it came from.
import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

ScreenTemplate {
    id: root
    screenName: "CalibratedScreen"
    title: tr("title")
    showBackButton: false

    signal finished()

    // calibrated_close_delay (ms, default 5000)
    property int closeDelay: { var v = parseInt(Config.get("calibrated_close_delay")); return isNaN(v) ? 5000 : Math.max(0, v) }
    // Happy firmware gestures (protocol ids): 1 Happy, 2 SuperHappy, 7 Love, 12 Victory.
    readonly property var happyGestures: [
        { id: 1,  image: "qrc:/images/android/animation_happy_button.png" },
        { id: 2,  image: "qrc:/images/android/animation_super_happy_button.png" },
        { id: 7,  image: "qrc:/images/android/animation_in_love_button.png" },
        { id: 12, image: "qrc:/images/android/animation_victory_button.png" }
    ]
    // The gesture chosen for this visit: the robot plays it and the image shows it.
    property var chosen: happyGestures[Math.floor(Math.random() * happyGestures.length)]
    readonly property var confettiColors: ["#e74c3c", "#e67e22", "#f1c40f", "#21a69b", "#2980b9", "#8e44ad", "#2d5a2d"]

    function tr(source) { return Translator.translate("CalibratedScreen.qml", source) }

    Component.onCompleted: {
        if (Robot.connected) Robot.sendData("H " + chosen.id + "\r")
        var list = [jumpAnim, wobbleAnim, pulseAnim, spinAnim]
        list[Math.floor(Math.random() * list.length)].start()
        closeTimer.start()
    }

    Timer { id: closeTimer; interval: root.closeDelay; onTriggered: root.finished() }

    Item {
        id: stage
        anchors.fill: parent
        clip: true

        // ── Zowi + text ──
        Column {
            anchors.centerIn: parent
            width: Math.min(parent.width - 60, 560)
            spacing: 18

            Item {
                id: zowi
                width: parent.width
                height: Math.min(stage.height * 0.4, 260)
                transformOrigin: Item.Bottom
                transform: Translate { id: shift }

                Image {
                    anchors.fill: parent
                    source: root.chosen.image
                    sourceSize.width: 960
                    sourceSize.height: 960
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
            }

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: root.tr("text")
                color: Config.get("color_accent") || "#21a69b"
                font.pixelSize: 16
                font.bold: true
            }
        }

        MouseArea { anchors.fill: parent; onClicked: root.finished() }
    }

    // ── Confetti: spread over the whole width of the screen. Each piece fades in
    // at the top, falls to the bottom edge and fades out there. Parented to the
    // screen itself so it covers the status bar and header too. The pieces are
    // created only once the screen has a real size, otherwise they would all
    // start at the top-left corner.
    Item {
        id: confetti
        parent: root
        x: 0
        y: 0
        width: root.width
        height: root.height
        z: 100
        enabled: false

        Repeater {
            model: confetti.width > 0 && confetti.height > 0 ? 80 : 0
            delegate: Rectangle {
                id: piece
                readonly property real startX: (index + Math.random()) / 80 * confetti.width
                readonly property real drift: (Math.random() - 0.5) * 120
                // Every piece is gone by the time the screen closes (closeDelay):
                // wait (<= 25 %) + fall (55-75 %) never exceeds 100 %.
                readonly property int fall: Math.max(1, root.closeDelay) * (0.55 + Math.random() * 0.2)
                readonly property int wait: Math.max(1, root.closeDelay) * Math.random() * 0.25
                width: 6 + Math.random() * 6
                height: width * (1 + Math.random())
                radius: 2
                color: root.confettiColors[index % root.confettiColors.length]
                x: startX
                y: -height
                opacity: 0
                rotation: Math.random() * 360

                SequentialAnimation {
                    running: true
                    PauseAnimation { duration: piece.wait }
                    ParallelAnimation {
                        NumberAnimation { target: piece; property: "y"; from: -piece.height
                                          to: confetti.height - piece.height
                                          duration: piece.fall; easing.type: Easing.InQuad }
                        NumberAnimation { target: piece; property: "x"; from: piece.startX
                                          to: piece.startX + piece.drift; duration: piece.fall }
                        NumberAnimation { target: piece; property: "rotation"
                                          to: piece.rotation + 360 * (index % 2 ? 1 : -1)
                                          duration: piece.fall }
                        SequentialAnimation {
                            NumberAnimation { target: piece; property: "opacity"; to: 1
                                              duration: piece.fall * 0.2 }
                            PauseAnimation { duration: piece.fall * 0.45 }
                            NumberAnimation { target: piece; property: "opacity"; to: 0
                                              duration: piece.fall * 0.35 }
                        }
                    }
                }
            }
        }
    }

    // ── Zowi animations (each ends at its neutral values) ──
    SequentialAnimation {
        id: jumpAnim
        loops: 2
        NumberAnimation { target: shift; property: "y"; to: -zowi.height * 0.15; duration: 220; easing.type: Easing.OutQuad }
        NumberAnimation { target: shift; property: "y"; to: 0; duration: 420; easing.type: Easing.OutBounce }
    }
    SequentialAnimation {
        id: wobbleAnim
        NumberAnimation { target: zowi; property: "rotation"; to: 10; duration: 160; easing.type: Easing.OutQuad }
        NumberAnimation { target: zowi; property: "rotation"; to: -10; duration: 280; easing.type: Easing.InOutQuad }
        NumberAnimation { target: zowi; property: "rotation"; to: 6; duration: 220; easing.type: Easing.InOutQuad }
        NumberAnimation { target: zowi; property: "rotation"; to: -3; duration: 180; easing.type: Easing.InOutQuad }
        NumberAnimation { target: zowi; property: "rotation"; to: 0; duration: 120 }
    }
    SequentialAnimation {
        id: pulseAnim
        loops: 2
        NumberAnimation { target: zowi; property: "scale"; to: 1.12; duration: 160; easing.type: Easing.OutQuad }
        NumberAnimation { target: zowi; property: "scale"; to: 1.0; duration: 200; easing.type: Easing.InQuad }
    }
    SequentialAnimation {
        id: spinAnim
        NumberAnimation { target: zowi; property: "rotation"; from: 0; to: 360; duration: 900; easing.type: Easing.InOutQuad }
    }
}
