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
        pad.forceActiveFocus()
    }
    Component.onDestruction: { releaseHeldKey(); Robot.setDataPollingEnabled(true) }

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
        pad.forceActiveFocus()          // keep the keyboard working after a mouse click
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

    // ── Keyboard control ────────────────────────────────────────────────────
    // Same keys as the CLI `control` command (the map lives in the core:
    // Commands.keyToken). Arrows / W A S D walk and moonwalk, Q E turn, + - change
    // the speed, the action letters and 1 2 3 do the rest. Hold a key to repeat,
    // like holding a button. Same rules as the buttons: no robot → notice; locked
    // movements stay locked (each family uses the achievement of its button).
    focus: true
    property int heldKey: -1
    property string heldToken: ""      // token of the held key (lights its button)
    property bool speedFlash: false     // brief highlight of the speed button

    // A key released while the screen lost focus (or was closed) would leave the
    // robot walking: stop as soon as the focus goes.
    function releaseHeldKey() {
        if (heldKey === -1) return
        heldKey = -1
        heldToken = ""
        stopHold()
    }
    onActiveFocusChanged: if (!activeFocus) releaseHeldKey()

    function keyActionFor(token) {
        switch (token) {
        case "up":        return { cmd: Commands.walkForward(currentSpeed), name: tr("walk_forward") }
        case "down":      return { cmd: Commands.walkBackward(currentSpeed), name: tr("walk_backward") }
        case "left":      return { cmd: Commands.moonwalkerLeft(currentSpeed, 30), name: tr("moonwalker_left") }
        case "right":     return { cmd: Commands.moonwalkerRight(currentSpeed, 30), name: tr("moonwalker_right") }
        case "turn_left": return { cmd: Commands.turnLeft(currentSpeed), name: tr("turn_left") }
        case "turn_right":return { cmd: Commands.turnRight(currentSpeed), name: tr("turn_right") }
        case "move_5":    return { cmd: Commands.updown(currentSpeed, 15), name: tr("updown") }
        case "move_8":    return { cmd: Commands.swing(currentSpeed, 15), name: tr("swing"), ach: "swing" }
        case "move_9":    return { cmd: Commands.crusaitoForward(currentSpeed, 30), name: tr("crusaito"), ach: "crusaito" }
        case "move_10":   return { cmd: Commands.crusaitoBackward(currentSpeed, 30), name: tr("crusaito"), ach: "crusaito" }
        case "move_11":   return { cmd: Commands.jump(currentSpeed), name: token }
        case "move_12":   return { cmd: Commands.flappingLeft(currentSpeed, 30), name: tr("flapping"), ach: "flapping" }
        case "move_13":   return { cmd: Commands.flappingRight(currentSpeed, 30), name: tr("flapping"), ach: "flapping" }
        case "move_14":   return { cmd: Commands.tiptoeSwing(currentSpeed, 15), name: token, ach: "tip_toe" }
        case "move_15":   return { cmd: Commands.bendForward(currentSpeed), name: tr("bend") }
        case "move_16":   return { cmd: Commands.bendBackward(currentSpeed), name: tr("bend") }
        case "move_17":   return { cmd: Commands.shakeLegLeft(currentSpeed), name: tr("shake_leg"), ach: "shake_leg" }
        case "move_18":   return { cmd: Commands.shakeLegRight(currentSpeed), name: tr("shake_leg"), ach: "shake_leg" }
        case "move_20":   return { cmd: Commands.ascendingTurn(currentSpeed, 15), name: token, ach: "ascending_turn" }
        }
        return null
    }

    function tokenForKeyEvent(event) {
        switch (event.key) {
        case Qt.Key_Up:    return "up"
        case Qt.Key_Down:  return "down"
        case Qt.Key_Left:  return "left"
        case Qt.Key_Right: return "right"
        }
        return Commands.keyToken(event.text)
    }

    function changeSpeed(faster) {
        var order = [2000, 1000, 700]
        var names = [tr("speed_slow"), tr("speed_medium"), tr("speed_fast")]
        var i = order.indexOf(currentSpeed)
        i = Math.max(0, Math.min(2, i + (faster ? 1 : -1)))
        setSpeed(order[i], names[i])
        speedFlash = true
        speedFlashTimer.restart()
    }
    Timer { id: speedFlashTimer; interval: 250; onTriggered: pad.speedFlash = false }

    Keys.onPressed: function(event) {
        if (event.isAutoRepeat) { event.accepted = true; return }
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) return
        var token = tokenForKeyEvent(event)
        if (token === "") return
        event.accepted = true
        if (!Robot.connected) { noRobotNotice.show(tr("connect_robot_first")); return }
        if (token === "speed_up" || token === "speed_down") { changeSpeed(token === "speed_up"); return }
        if (heldKey !== -1) return          // one key at a time, like the buttons
        var action = keyActionFor(token)
        if (!action) return
        if (action.ach && Achievements.locking && Achievements.unlockedIds.indexOf(action.ach) < 0) {
            Achievements.showLockedHint(action.ach)
            return
        }
        heldKey = event.key
        heldToken = token
        startHold(action.cmd, action.name)
    }
    Keys.onReleased: function(event) {
        if (event.isAutoRepeat) { event.accepted = true; return }
        if (event.key === heldKey) {
            heldKey = -1
            heldToken = ""
            stopHold()
            event.accepted = true
        }
    }

    Rectangle {
        id: movementPad
        opacity: Robot.connected ? 1.0 : 0.4   // dimmed without a robot, like the Mouths Editor tile
        anchors {
            left: parent.left
            verticalCenter: parent.verticalCenter
            margins: 20
        }
        width: rectangleWidth
        height: rectangleWidth
        color: Theme.bgConnected
        radius: 15
        border.color: Theme.primary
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
                // Lit while its keyboard key is held (same image as a mouse press).
                property bool keyHeld: pad.heldToken === "turn_left"
                onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_turn_left_button.png" : "qrc:/images/android/pad_turn_left_button.png"
                HoverTip { text: tr("turn_left") }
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
                // Lit while its keyboard key is held (same image as a mouse press).
                property bool keyHeld: pad.heldToken === "turn_right"
                onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_turn_right_button.png" : "qrc:/images/android/pad_turn_right_button.png"
                HoverTip { text: tr("turn_right") }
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
                // Lit while its keyboard key is held (same image as a mouse press).
                property bool keyHeld: pad.heldToken === "up"
                onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_walk_forward.png" : "qrc:/images/android/pad_walk_forward.png"
                HoverTip { text: tr("walk_forward") }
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
                    // Lit while its keyboard key is held (same image as a mouse press).
                    property bool keyHeld: pad.heldToken === "left"
                    onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_moonwalker_left.png" : "qrc:/images/android/pad_moonwalker_left.png"
                    HoverTip { text: tr("moonwalker_left") }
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
                    // Lit while its keyboard key is held (same image as a mouse press).
                    property bool keyHeld: pad.heldToken === "right"
                    onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_moonwalker_right.png" : "qrc:/images/android/pad_moonwalker_right.png"
                    HoverTip { text: tr("moonwalker_right") }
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
                // Lit while its keyboard key is held (same image as a mouse press).
                property bool keyHeld: pad.heldToken === "down"
                onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_walk_backward.png" : "qrc:/images/android/pad_walk_backward.png"
                HoverTip { text: tr("walk_backward") }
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
        opacity: Robot.connected ? 1.0 : 0.4
        anchors {
            right: parent.right
            verticalCenter: parent.verticalCenter
            margins: 20
        }
        width: rectangleWidth
        height: rectangleWidth
        color: Theme.bgConnected
        radius: 15
        border.color: Theme.primary
        border.width: 2

        Column {
            anchors.centerIn: parent
            spacing: 5

            Row {
                spacing: 5
                anchors.horizontalCenter: parent.horizontalCenter

                Image {
                    id: bendBtn
                    // Lit while its keyboard key is held (same image as a mouse press).
                    property bool keyHeld: pad.heldToken === "move_15" || pad.heldToken === "move_16"
                    onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_bend_button.png" : "qrc:/images/android/pad_bend_button.png"
                    HoverTip { text: tr("bend") }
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

                Item {
                    width: 80
                    height: 80
                    Image {
                        id: shakeLegBtn
                        // Lit while its keyboard key is held (same image as a mouse press).
                        property bool keyHeld: pad.heldToken === "move_17" || pad.heldToken === "move_18"
                        onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_shake_leg_button.png" : "qrc:/images/android/pad_shake_leg_button.png"
                        HoverTip { text: tr("shake_leg") }
                        width: 80
                        height: 80
                        source: "qrc:/images/android/pad_shake_leg_button.png"
                        sourceSize.width: 80
                        sourceSize.height: 80
                        fillMode: Image.PreserveAspectFit

                        // Locked until its achievement is earned (only while the achievements layer locks content).
                        readonly property string achievementId: "shake_leg"
                        readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                        opacity: unlocked ? 1.0 : 0.4

                        MouseArea {
                            cursorShape: parent.unlocked ? Qt.PointingHandCursor : Qt.ForbiddenCursor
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
                    // Outside the dimmed button, so the padlock keeps full colour.
                    LockBadge { visible: !shakeLegBtn.unlocked }
                }
            }

            Row {
                spacing: 5
                anchors.horizontalCenter: parent.horizontalCenter

                Image {
                    id: updownBtn
                    // Lit while its keyboard key is held (same image as a mouse press).
                    property bool keyHeld: pad.heldToken === "move_5"
                    onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_updown_button.png" : "qrc:/images/android/pad_updown_button.png"
                    HoverTip { text: tr("updown") }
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

                Item {
                    width: 80
                    height: 80
                    Image {
                        id: jitterBtn
                        HoverTip { text: tr("jitter") }
                        width: 80
                        height: 80
                        source: "qrc:/images/android/pad_jitter_button.png"
                        sourceSize.width: 80
                        sourceSize.height: 80
                        fillMode: Image.PreserveAspectFit

                        // Locked until its achievement is earned (only while the achievements layer locks content).
                        readonly property string achievementId: "jitter"
                        readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                        opacity: unlocked ? 1.0 : 0.4

                        MouseArea {
                            cursorShape: parent.unlocked ? Qt.PointingHandCursor : Qt.ForbiddenCursor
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
                    // Outside the dimmed button, so the padlock keeps full colour.
                    LockBadge { visible: !jitterBtn.unlocked }
                }

                Item {
                    width: 80
                    height: 80
                    Image {
                        id: swingBtn
                        // Lit while its keyboard key is held (same image as a mouse press).
                        property bool keyHeld: pad.heldToken === "move_8"
                        onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_swing_button.png" : "qrc:/images/android/pad_swing_button.png"
                        HoverTip { text: tr("swing") }
                        width: 80
                        height: 80
                        source: "qrc:/images/android/pad_swing_button.png"
                        sourceSize.width: 80
                        sourceSize.height: 80
                        fillMode: Image.PreserveAspectFit

                        // Locked until its achievement is earned (only while the achievements layer locks content).
                        readonly property string achievementId: "swing"
                        readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                        opacity: unlocked ? 1.0 : 0.4

                        MouseArea {
                            cursorShape: parent.unlocked ? Qt.PointingHandCursor : Qt.ForbiddenCursor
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
                    // Outside the dimmed button, so the padlock keeps full colour.
                    LockBadge { visible: !swingBtn.unlocked }
                }
            }

            Row {
                spacing: 5
                anchors.horizontalCenter: parent.horizontalCenter

                Item {
                    width: 80
                    height: 80
                    Image {
                        id: flappingBtn
                        // Lit while its keyboard key is held (same image as a mouse press).
                        property bool keyHeld: pad.heldToken === "move_12" || pad.heldToken === "move_13"
                        onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_flapping_button.png" : "qrc:/images/android/pad_flapping_button.png"
                        HoverTip { text: tr("flapping") }
                        width: 80
                        height: 80
                        source: "qrc:/images/android/pad_flapping_button.png"
                        sourceSize.width: 80
                        sourceSize.height: 80
                        fillMode: Image.PreserveAspectFit

                        // Locked until its achievement is earned (only while the achievements layer locks content).
                        readonly property string achievementId: "flapping"
                        readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                        opacity: unlocked ? 1.0 : 0.4

                        MouseArea {
                            cursorShape: parent.unlocked ? Qt.PointingHandCursor : Qt.ForbiddenCursor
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
                    // Outside the dimmed button, so the padlock keeps full colour.
                    LockBadge { visible: !flappingBtn.unlocked }
                }

                Item {
                    width: 80
                    height: 80
                    Image {
                        id: crusaitoBtn
                        // Lit while its keyboard key is held (same image as a mouse press).
                        property bool keyHeld: pad.heldToken === "move_9" || pad.heldToken === "move_10"
                        onKeyHeldChanged: source = keyHeld ? "qrc:/images/android/pressed_pad_crusaito_button.png" : "qrc:/images/android/pad_crusaito_button.png"
                        HoverTip { text: tr("crusaito") }
                        width: 80
                        height: 80
                        source: "qrc:/images/android/pad_crusaito_button.png"
                        sourceSize.width: 80
                        sourceSize.height: 80
                        fillMode: Image.PreserveAspectFit

                        // Locked until its achievement is earned (only while the achievements layer locks content).
                        readonly property string achievementId: "crusaito"
                        readonly property bool unlocked: !Achievements.locking || Achievements.unlockedIds.indexOf(achievementId) >= 0
                        opacity: unlocked ? 1.0 : 0.4

                        MouseArea {
                            cursorShape: parent.unlocked ? Qt.PointingHandCursor : Qt.ForbiddenCursor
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
                    // Outside the dimmed button, so the padlock keeps full colour.
                    LockBadge { visible: !crusaitoBtn.unlocked }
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
                HoverTip { text: tr("tip_mouths") }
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
                HoverTip { text: tr("tip_gestures") }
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
                HoverTip { text: tr("tip_sounds") }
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
                // Bumps while the speed is changed from the keyboard.
                scale: pad.speedFlash ? 1.2 : 1.0
                Behavior on scale { NumberAnimation { duration: 100 } }

                Image {
                    id: speedSlowBtn
                    HoverTip { text: tr("tip_speed").arg(tr("speed_slow")) }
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
                    HoverTip { text: tr("tip_speed").arg(tr("speed_medium")) }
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
                    HoverTip { text: tr("tip_speed").arg(tr("speed_fast")) }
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

    // Without a robot the screen can be looked at but not used: every press on
    // it explains why (movements, gestures, mouths, sounds, speed).
    MessageBar {
        id: noRobotNotice
        parent: pad
        z: 100
    }
    // One catcher per panel (not the whole screen, so the back button and the
    // background are untouched). The forbidden cursor is only for locked buttons.
    Repeater {
        model: [movementPad, actionPad]   // the control panel (mouths, gestures, sounds, speed) stays usable
        MouseArea {
            required property var modelData
            x: modelData.x; y: modelData.y
            width: modelData.width; height: modelData.height
            z: 50
            enabled: !Robot.connected
            cursorShape: Qt.PointingHandCursor   // a press explains why nothing happens, like the games
            onPressed: noRobotNotice.show(pad.tr("connect_robot_first"))
        }
    }
}
