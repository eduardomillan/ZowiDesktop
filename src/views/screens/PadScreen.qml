// PadScreen: Interactive gamepad to control Zowi robot
// Movement controls (arrows + turns) + action buttons + speed control
import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

ScreenTemplate {
    id: pad
    screenName: "PadScreen"
    title: tr("title")
    subtitle: tr("subtitle")
    showBackButton: true

    // The identity poll (E/I/B burst) makes the robot run zowi.home() when
    // it drains its queue, interrupting any movement — pause it while a pad
    // button is held (same as CalibrationScreen does while servoing).
    Component.onCompleted: {
        Robot.setDataPollingEnabled(true)
        Achievements.gamepadOpened()   // first visit (counts towards "shake_leg")
    }
    Component.onDestruction: Robot.setDataPollingEnabled(true)

    function tr(source) { return Translator.translate("PadScreen.qml", source) }

    property int currentSpeed: 1000
    property string speedName: tr("speed_medium")
    property string currentCommand: ""
    property string currentAction: ""
    property int rectangleWidth: 290
    property int buttonPadSize: 110
    property int buttonExtraSize: 80

    signal mouthScreenRequested()
    signal gestureScreenRequested()
    signal soundScreenRequested()

    Timer {
        id: repeatTimer
        interval: 200
        repeat: true
        onTriggered: {
            if (currentCommand !== "") {
                sendCommand(currentCommand, currentAction)
            }
        }
    }

    function startHold(cmd, actionName) {
        currentCommand = cmd
        currentAction = actionName
        Robot.setDataPollingEnabled(false)
        sendCommand(cmd, actionName)
        repeatTimer.start()
    }

    function stopHold() {
        repeatTimer.stop()
        currentCommand = ""
        currentAction = ""
        Robot.setDataPollingEnabled(true)
        sendStop()
    }

    function sendCommand(cmd, actionName) {
        if (Robot.connected) {
            Robot.sendData(cmd)
            console.log("[PadScreen] " + actionName + ": " + cmd)
        } else {
            console.log("[PadScreen] Not connected, cannot send: " + actionName)
        }
    }

    function sendStop() {
        if (Robot.connected) {
            Robot.sendData(Commands.stop())
        }
    }

    function setSpeed(speed, name) {
        currentSpeed = speed
        speedName = name
    }

    Rectangle {
        id: movementPad
        anchors {
            left: parent.left
            verticalCenter: parent.verticalCenter
            margins: 20
        }
        width: rectangleWidth
        height: rectangleWidth
        color: Config.get("color_bg_connected") || "#e8f5e8"
        radius: 15
        border.color: Config.get("color_primary") || "#2d5a2d"
        border.width: 2

        Row {
            id: turnRow
            anchors {
                top: parent.top
                horizontalCenter: parent.horizontalCenter
                topMargin: 20
            }
            spacing: 100

            Image {
                id: turnLeftBtn
                width: 80
                height: 80
                source: "qrc:/images/android/pad_turn_left_button.png"
                sourceSize.width: 80
                sourceSize.height: 80
                fillMode: Image.PreserveAspectFit

                MouseArea {
                    cursorShape: Qt.PointingHandCursor
                    anchors.fill: parent
                    onPressed: {
                        parent.source = "qrc:/images/android/pressed_pad_turn_left_button.png"
                        startHold(Commands.turnLeft(currentSpeed), tr("turn_left"))
                    }
                    onReleased: {
                        parent.source = "qrc:/images/android/pad_turn_left_button.png"
                        stopHold()
                    }
                }
            }

            Image {
                id: turnRightBtn
                width: 80
                height: 80
                source: "qrc:/images/android/pad_turn_right_button.png"
                sourceSize.width: 80
                sourceSize.height: 80
                fillMode: Image.PreserveAspectFit

                MouseArea {
                    cursorShape: Qt.PointingHandCursor
                    anchors.fill: parent
                    onPressed: {
                        parent.source = "qrc:/images/android/pressed_pad_turn_right_button.png"
                        startHold(Commands.turnRight(currentSpeed), tr("turn_right"))
                    }
                    onReleased: {
                        parent.source = "qrc:/images/android/pad_turn_right_button.png"
                        stopHold()
                    }
                }
            }
        }

        Column {
            anchors.centerIn: parent
            spacing: 0

            Image {
                id: upBtn
                width: buttonPadSize
                height: buttonPadSize
                transform: Translate { y: 40 }
                source: "qrc:/images/android/pad_walk_forward.png"
                sourceSize.width: buttonPadSize
                sourceSize.height: buttonPadSize
                fillMode: Image.PreserveAspectFit
                anchors.horizontalCenter: parent.horizontalCenter

                MouseArea {
                    cursorShape: Qt.PointingHandCursor
                    anchors.fill: parent
                    onPressed: {
                        parent.source = "qrc:/images/android/pressed_pad_walk_forward.png"
                        startHold(Commands.walkForward(currentSpeed), tr("walk_forward"))
                    }
                    onReleased: {
                        parent.source = "qrc:/images/android/pad_walk_forward.png"
                        stopHold()
                    }
                }
            }

            Row {
                spacing: 50
                anchors.horizontalCenter: parent.horizontalCenter

                Image {
                    id: leftBtn
                    width: buttonPadSize
                    height: buttonPadSize
                    transform: Translate { x: 10 }
                    source: "qrc:/images/android/pad_moonwalker_left.png"
                    sourceSize.width: buttonPadSize
                    sourceSize.height: buttonPadSize
                    fillMode: Image.PreserveAspectFit

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: {
                            parent.source = "qrc:/images/android/pressed_pad_moonwalker_left.png"
                            startHold(Commands.moonwalkerLeft(currentSpeed, 30), tr("moonwalker_left"))
                        }
                        onReleased: {
                            parent.source = "qrc:/images/android/pad_moonwalker_left.png"
                            stopHold()
                        }
                    }
                }

                Image {
                    id: rightBtn
                    width: buttonPadSize
                    height: buttonPadSize
                    transform: Translate { x: -10 }
                    source: "qrc:/images/android/pad_moonwalker_right.png"
                    sourceSize.width: buttonPadSize
                    sourceSize.height: buttonPadSize
                    fillMode: Image.PreserveAspectFit

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: {
                            parent.source = "qrc:/images/android/pressed_pad_moonwalker_right.png"
                            startHold(Commands.moonwalkerRight(currentSpeed, 30), tr("moonwalker_right"))
                        }
                        onReleased: {
                            parent.source = "qrc:/images/android/pad_moonwalker_right.png"
                            stopHold()
                        }
                    }
                }
            }

            Image {
                id: downBtn
                width: buttonPadSize
                height: buttonPadSize
                transform: Translate { y: -40 }
                source: "qrc:/images/android/pad_walk_backward.png"
                sourceSize.width: buttonPadSize
                sourceSize.height: buttonPadSize
                fillMode: Image.PreserveAspectFit
                anchors.horizontalCenter: parent.horizontalCenter

                MouseArea {
                    cursorShape: Qt.PointingHandCursor
                    anchors.fill: parent
                    onPressed: {
                        parent.source = "qrc:/images/android/pressed_pad_walk_backward.png"
                        startHold(Commands.walkBackward(currentSpeed), tr("walk_backward"))
                    }
                    onReleased: {
                        parent.source = "qrc:/images/android/pad_walk_backward.png"
                        stopHold()
                    }
                }
            }
        }
    }

    Rectangle {
        id: actionPad
        anchors {
            right: parent.right
            verticalCenter: parent.verticalCenter
            margins: 20
        }
        width: rectangleWidth
        height: rectangleWidth
        color: Config.get("color_bg_connected") || "#e8f5e8"
        radius: 15
        border.color: Config.get("color_primary") || "#2d5a2d"
        border.width: 2

        Column {
            anchors.centerIn: parent
            spacing: 5

            Row {
                spacing: 5
                anchors.horizontalCenter: parent.horizontalCenter

                Image {
                    id: bendBtn
                    width: 80
                    height: 80
                    source: "qrc:/images/android/pad_bend_button.png"
                    sourceSize.width: 80
                    sourceSize.height: 80
                    fillMode: Image.PreserveAspectFit

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: {
                            parent.source = "qrc:/images/android/pressed_pad_bend_button.png"
                            startHold(Commands.bendForward(currentSpeed), tr("bend"))
                        }
                        onReleased: {
                            parent.source = "qrc:/images/android/pad_bend_button.png"
                            stopHold()
                        }
                    }
                }

                Image {
                    id: shakeLegBtn
                    width: 80
                    height: 80
                    source: "qrc:/images/android/pad_shake_leg_button.png"
                    sourceSize.width: 80
                    sourceSize.height: 80
                    fillMode: Image.PreserveAspectFit

                    // Locked until its achievement is earned (only while the achievements layer locks content).
                    readonly property string achievementId: "shake_leg"
                    readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                    opacity: unlocked ? 1.0 : 0.35

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: {
                            if (!parent.unlocked) { Achievements.showLockedHint(parent.achievementId); return }
                            parent.source = "qrc:/images/android/pressed_pad_shake_leg_button.png"
                            startHold(Commands.shakeLegLeft(currentSpeed), tr("shake_leg"))
                        }
                        onReleased: {
                            if (!parent.unlocked) return
                            parent.source = "qrc:/images/android/pad_shake_leg_button.png"
                            stopHold()
                        }
                    }
                }
            }

            Row {
                spacing: 5
                anchors.horizontalCenter: parent.horizontalCenter

                Image {
                    id: updownBtn
                    width: 80
                    height: 80
                    source: "qrc:/images/android/pad_updown_button.png"
                    sourceSize.width: 80
                    sourceSize.height: 80
                    fillMode: Image.PreserveAspectFit

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: {
                            parent.source = "qrc:/images/android/pressed_pad_updown_button.png"
                            startHold(Commands.updown(currentSpeed, 15), tr("updown"))
                        }
                        onReleased: {
                            parent.source = "qrc:/images/android/pad_updown_button.png"
                            stopHold()
                        }
                    }
                }

                Image {
                    id: jitterBtn
                    width: 80
                    height: 80
                    source: "qrc:/images/android/pad_jitter_button.png"
                    sourceSize.width: 80
                    sourceSize.height: 80
                    fillMode: Image.PreserveAspectFit

                    // Locked until its achievement is earned (only while the achievements layer locks content).
                    readonly property string achievementId: "jitter"
                    readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                    opacity: unlocked ? 1.0 : 0.35

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: {
                            if (!parent.unlocked) { Achievements.showLockedHint(parent.achievementId); return }
                            parent.source = "qrc:/images/android/pressed_pad_jitter_button.png"
                            startHold(Commands.jitter(currentSpeed, 15), tr("jitter"))
                        }
                        onReleased: {
                            if (!parent.unlocked) return
                            parent.source = "qrc:/images/android/pad_jitter_button.png"
                            stopHold()
                        }
                    }
                }

                Image {
                    id: swingBtn
                    width: 80
                    height: 80
                    source: "qrc:/images/android/pad_swing_button.png"
                    sourceSize.width: 80
                    sourceSize.height: 80
                    fillMode: Image.PreserveAspectFit

                    // Locked until its achievement is earned (only while the achievements layer locks content).
                    readonly property string achievementId: "swing"
                    readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                    opacity: unlocked ? 1.0 : 0.35

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: {
                            if (!parent.unlocked) { Achievements.showLockedHint(parent.achievementId); return }
                            parent.source = "qrc:/images/android/pressed_pad_swing_button.png"
                            startHold(Commands.swing(currentSpeed, 15), tr("swing"))
                        }
                        onReleased: {
                            if (!parent.unlocked) return
                            parent.source = "qrc:/images/android/pad_swing_button.png"
                            stopHold()
                        }
                    }
                }
            }

            Row {
                spacing: 5
                anchors.horizontalCenter: parent.horizontalCenter

                Image {
                    id: flappingBtn
                    width: 80
                    height: 80
                    source: "qrc:/images/android/pad_flapping_button.png"
                    sourceSize.width: 80
                    sourceSize.height: 80
                    fillMode: Image.PreserveAspectFit

                    // Locked until its achievement is earned (only while the achievements layer locks content).
                    readonly property string achievementId: "flapping"
                    readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                    opacity: unlocked ? 1.0 : 0.35

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: {
                            if (!parent.unlocked) { Achievements.showLockedHint(parent.achievementId); return }
                            parent.source = "qrc:/images/android/pressed_pad_flapping_button.png"
                            startHold(Commands.flappingLeft(currentSpeed, 30), tr("flapping"))
                        }
                        onReleased: {
                            if (!parent.unlocked) return
                            parent.source = "qrc:/images/android/pad_flapping_button.png"
                            stopHold()
                        }
                    }
                }

                Image {
                    id: crusaitoBtn
                    width: 80
                    height: 80
                    source: "qrc:/images/android/pad_crusaito_button.png"
                    sourceSize.width: 80
                    sourceSize.height: 80
                    fillMode: Image.PreserveAspectFit

                    // Locked until its achievement is earned (only while the achievements layer locks content).
                    readonly property string achievementId: "crusaito"
                    readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                    opacity: unlocked ? 1.0 : 0.35

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: {
                            if (!parent.unlocked) { Achievements.showLockedHint(parent.achievementId); return }
                            parent.source = "qrc:/images/android/pressed_pad_crusaito_button.png"
                            startHold(Commands.crusaitoForward(currentSpeed, 30), tr("crusaito"))
                        }
                        onReleased: {
                            if (!parent.unlocked) return
                            parent.source = "qrc:/images/android/pad_crusaito_button.png"
                            stopHold()
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        id: controlPad
        anchors {
            horizontalCenter: parent.horizontalCenter
            verticalCenter: parent.verticalCenter
            margins: 20
        }
        width: rectangleWidth
        height: rectangleWidth
        color: "transparent"
        border.width: 0

        Column {
            anchors.centerIn: parent
            spacing: 20

            Image {
                id: mouthsBtn
                width: buttonExtraSize
                height: buttonExtraSize
                source: "qrc:/images/android/smile_button.png"
                sourceSize.width: buttonExtraSize
                sourceSize.height: buttonExtraSize
                fillMode: Image.PreserveAspectFit

                MouseArea {
                    cursorShape: Qt.PointingHandCursor
                    anchors.fill: parent
                    onClicked: pad.mouthScreenRequested()
                }
            }

            Image {
                id: animsBtn
                width: buttonExtraSize
                height: buttonExtraSize
                source: "qrc:/images/android/animation_happy_button.png"
                sourceSize.width: buttonExtraSize
                sourceSize.height: buttonExtraSize
                fillMode: Image.PreserveAspectFit

                MouseArea {
                    cursorShape: Qt.PointingHandCursor
                    anchors.fill: parent
                    onClicked: pad.gestureScreenRequested()
                }
            }

            Image {
                id: soundsBtn
                width: buttonExtraSize
                height: buttonExtraSize
                source: "qrc:/images/sounds/sound_button_sing.png"
                sourceSize.width: buttonExtraSize
                sourceSize.height: buttonExtraSize
                fillMode: Image.PreserveAspectFit

                MouseArea {
                    cursorShape: Qt.PointingHandCursor
                    anchors.fill: parent
                    onClicked: pad.soundScreenRequested()
                }
            }

            Item {
                id: speedControl
                width: buttonExtraSize
                height: buttonExtraSize

                Image {
                    id: speedSlowBtn
                    anchors.fill: parent
                    source: "qrc:/images/android/pad_speed_slow_button.png"
                    sourceSize.width: buttonExtraSize
                    sourceSize.height: buttonExtraSize
                    fillMode: Image.PreserveAspectFit
                    visible: currentSpeed === 2000

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onClicked: {
                            setSpeed(1000, tr("speed_medium"))
                            console.log("[PadScreen] Speed: medium (1000ms)")
                        }
                    }
                }

                Image {
                    id: speedMediumBtn
                    anchors.fill: parent
                    source: "qrc:/images/android/pad_speed_medium_button.png"
                    sourceSize.width: buttonExtraSize
                    sourceSize.height: buttonExtraSize
                    fillMode: Image.PreserveAspectFit
                    visible: currentSpeed === 1000

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onClicked: {
                            setSpeed(700, tr("speed_fast"))
                            console.log("[PadScreen] Speed: fast (700ms)")
                        }
                    }
                }

                Image {
                    id: speedFastBtn
                    anchors.fill: parent
                    source: "qrc:/images/android/pad_speed_fast_button.png"
                    sourceSize.width: buttonExtraSize
                    sourceSize.height: buttonExtraSize
                    fillMode: Image.PreserveAspectFit
                    visible: currentSpeed === 700

                    MouseArea {
                        cursorShape: Qt.PointingHandCursor
                        anchors.fill: parent
                        onClicked: {
                            setSpeed(2000, tr("speed_slow"))
                            console.log("[PadScreen] Speed: slow (2000ms)")
                        }
                    }
                }
            }
        }
    }
}
