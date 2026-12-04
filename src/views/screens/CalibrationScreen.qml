// CalibrationScreen: interactive servo-trim calibration for Zowi.
// Mirrors ZowiAppReborn's CalibrationViewActivity (a single 4-step pager):
//   WARNING → LEGS → FEET → CHECK
// All calibration state lives in the shared zowi::CalibrationSession (exposed
// to QML as `Calibration`): the trims, clamps (±30°), the generated G/C
// commands and the "one G in flight" debounce policy. This screen only renders
// the pager and forwards the user's adjustments; A VICTORY gesture (H 12) plays
// after saving.
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "../components"

ScreenTemplate {
    id: root
    screenName: "CalibrationScreen"
    title: tr("calibration")
    showBackButton: true
    interceptBack: true

    // Back goes one step back (CHECK → FEET → LEGS); from LEGS or WARNING it leaves.
    onBackIntercepted: {
        if (Calibration.step >= 2) showStep(Calibration.step - 1)
        else cancelCalibration()
    }

    // Servo indices for CalibrationSession (YL YR RL RR).
    readonly property int yl: 0
    readonly property int yr: 1
    readonly property int rl: 2
    readonly property int rr: 3
    property int buttonHeight: 56  // Configurable button height

    function tr(source) { return Translator.translate("CalibrationScreen.qml", source) }
    function send(cmd) { if (Robot.connected) Robot.sendData(cmd) }
    function playVictory() { send("H 12\r") }

    // Project image shown below the title/subtitle (centered). Width is
    // parametrizable; height is derived proportionally from the source aspect.
    property real projectImageWidth: 200
    Image {
        id: projectImage
        anchors {
            horizontalCenter: parent.horizontalCenter
            top: parent.top
            topMargin: 10
        }
        width: root.projectImageWidth
        source: "qrc:/images/android/project_gravity_image.png"
        fillMode: Image.PreserveAspectFit
        visible: Calibration.step === 0
    }

    // Live-update the move via G after a trim change. Core's shouldSend keeps at
    // most one G in flight; if a change falls inside the debounce window it is
    // coalesced (the most recent value stays in the session), and this timer
    // re-emits it as soon as the window elapses — mirroring the CLI's needSend
    // loop so a quick press is never lost.
    Timer {
        id: sendTimer
        interval: 200
        repeat: false
        onTriggered: root.flushServos()
    }

    function adjust(index, delta) {
        if (Calibration.adjust(index, delta)) {
            flushServos()
        }
    }

    // Attempt a live G now; if core coalesces it, schedule a retry so the latest
    // trim is always flushed within the debounce window.
    function flushServos() {
        sendTimer.stop()
        if (!Calibration.sendServos()) {
            sendTimer.start()
        }
    }

    function cancelPendingServos() { sendTimer.stop() }

    // Zero the trims in the firmware too (as the Android app does): it adds its
    // stored trims to every G position, so old trims would shift the pose seen
    // while calibrating. C also homes the servos.
    function resetToNeutral() {
        cancelPendingServos()
        Calibration.reset()
        send("C 0 0 0 0\r")
        // Show the neutral pose (all servos at 90°) now, so the first click only
        // changes the servo that was pressed. The timer sends G after C is done.
        sendTimer.restart()
    }

    // C makes the firmware home() with the OLD trims, then stores the new ones
    // without moving. Give it time to finish, park the servos with the new
    // trims (S), play the gesture and only then (optionally) leave the screen.
    // Emitted once the trims are saved and the robot is parked; the caller shows
    // the celebration screen and leaves this one.
    signal calibrated()
    // Emitted when "Confirm" is pressed, so the window can show the wait cursor.
    signal saving()
    property bool leaveAfterSave: false
    Timer {
        id: afterSaveTimer
        interval: 800
        repeat: false
        onTriggered: {
            root.send("S\r")
            if (root.leaveAfterSave) {
                // The celebration screen plays the robot's happy gesture.
                root.leaveAfterSave = false
                root.calibrated()
            } else {
                root.playVictory()
            }
        }
    }

    function saveTrims(leave) {
        cancelPendingServos()
        leaveAfterSave = leave
        send(Calibration.trimsCommand())
        afterSaveTimer.restart()
    }

    function testMovement() { saveTrims(false) }

    function confirmSave() {
        if (leaveAfterSave) return   // already saving
        saving()
        saveTrims(true)
    }

    // Leaving without confirming: park the servos (a live G pose may be left).
    function cancelCalibration() {
        cancelPendingServos()
        send(Calibration.resetToNeutral())
        root.backClicked()
    }

    function showStep(s) { Calibration.jumpToStep(s) }

    Component.onCompleted: {
        // Always start a fresh calibration on step 0 with trims zeroed. The
        // controller is a single global instance whose session keeps its state
        // between screen openings, so without this a previous run's step 3
        // would reappear. The preview can still open on a specific step by
        // exposing PreviewStep (zowi_screen_preview --step N).
        if (typeof PreviewStep !== "undefined")
            Calibration.jumpToStep(PreviewStep)
        else
            Calibration.reset()
        // Keep the BLE channel clean during calibration: pause the periodic
        // name/appId/battery poll so only live G commands are in flight,
        // exactly like zowi_cli calibrate. Resume it when the screen goes away.
        Robot.setDataPollingEnabled(false)
        root.forceActiveFocus()
    }

    Component.onDestruction: Robot.setDataPollingEnabled(true)

    // ── Content: a 4-step StackLayout mirroring the Android pager ──
    StackLayout {
        id: steps
        anchors {
top: Calibration.step === 0 ? projectImage.bottom : parent.top
                topMargin: 10
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        currentIndex: Calibration.step

        // ── Step 0: WARNING ──────────────────────────────────────
        Item {
            Column {
                anchors.centerIn: parent
                width: Math.min(parent.width - 60, 560)
                spacing: 24

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.tr("warning")
                    color: Config.get("color_primary") || "#2d5a2d"
                    font.pixelSize: 15
                }

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.tr("warning_neutral")
                    color: Config.get("color_warning_pressed") || "#d35400"
                    font.pixelSize: 15
                    font.bold: true
                }

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.tr("warning_vibration")
                    color: Config.get("color_error") || "#c0392b"
                    font.pixelSize: 15
                    font.bold: true
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 20

                    HandButton {
                        id: cancelButton
                        implicitWidth: 200
                        height: root.buttonHeight
                        text: root.tr("cancel")
                        background: Rectangle {
                            color: cancelButton.pressed ? Config.get("color_danger_pressed") || "#c0392b" : Config.get("color_danger") || "#e74c3c"
                            radius: 28
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#ffffff"
                            font.pixelSize: 16
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: root.cancelCalibration()
                    }

                    HandButton {
                        id: continueButton
                        implicitWidth: 200
                        height: root.buttonHeight
                        text: root.tr("continue")
                        background: Rectangle {
                            color: continueButton.pressed ? Config.get("color_accent_pressed") || "#17736c" : Config.get("color_accent") || "#21a69b"
                            radius: 28
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#ffffff"
                            font.pixelSize: 16
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            root.resetToNeutral()
                            root.showStep(1)
                        }
                    }
                }
            }
        }

        // ── Step 1: LEGS (YL / YR) ──────────────────────────────
        Item {
            Column {
                anchors.centerIn: parent
                width: Math.min(parent.width - 60, 620)
                spacing: 18

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: "qrc:/images/android/calibrate_legs_image.png"
                    sourceSize.height: 120
                    sourceSize.width: 200
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.tr("legs_mount_tip")
                    color: Config.get("color_warning") || "#e67e22"
                    font.pixelSize: 14
                    font.bold: true
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 60

                    CalibrationTrimColumn {
                        label: root.tr("left_leg")
                        shortLabel: "YL"
                        value: Calibration.trimYL
                        onPlus: root.adjust(root.yl, 1)
                        onMinus: root.adjust(root.yl, -1)
                        onPlusCoarse: root.adjust(root.yl, 10)
                        onMinusCoarse: root.adjust(root.yl, -10)
                    }

                    CalibrationTrimColumn {
                        label: root.tr("right_leg")
                        shortLabel: "YR"
                        value: Calibration.trimYR
                        onPlus: root.adjust(root.yr, 1)
                        onMinus: root.adjust(root.yr, -1)
                        onPlusCoarse: root.adjust(root.yr, 10)
                        onMinusCoarse: root.adjust(root.yr, -10)
                    }
                }

                HandButton {
                    id: nextStepButton
                    anchors.horizontalCenter: parent.horizontalCenter
                    implicitWidth: 260
                    height: 56
                    text: root.tr("next_step")
                    background: Rectangle {
                        color: nextStepButton.pressed ? Config.get("color_accent_pressed") || "#17736c" : Config.get("color_accent") || "#21a69b"
                        radius: 28
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#ffffff"
                        font.pixelSize: 16
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: root.showStep(2)
                }
            }
        }

        // ── Step 2: FEET (RL / RR) ──────────────────────────────
        Item {
            Column {
                anchors.centerIn: parent
                width: Math.min(parent.width - 60, 620)
                spacing: 18

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: "qrc:/images/android/calibrate_feet_image.png"
                    sourceSize.height: 120
                    sourceSize.width: 200
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.tr("feet_tip")
                    color: Config.get("color_accent") || "#21a69b"
                    font.pixelSize: 14
                    font.bold: true
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 60

                    CalibrationTrimColumn {
                        label: root.tr("left_foot")
                        shortLabel: "RL"
                        value: Calibration.trimRL
                        onPlus: root.adjust(root.rl, 1)
                        onMinus: root.adjust(root.rl, -1)
                        onPlusCoarse: root.adjust(root.rl, 10)
                        onMinusCoarse: root.adjust(root.rl, -10)
                    }

                    CalibrationTrimColumn {
                        label: root.tr("right_foot")
                        shortLabel: "RR"
                        value: Calibration.trimRR
                        onPlus: root.adjust(root.rr, 1)
                        onMinus: root.adjust(root.rr, -1)
                        onPlusCoarse: root.adjust(root.rr, 10)
                        onMinusCoarse: root.adjust(root.rr, -10)
                    }
                }

                HandButton {
                    id: finishButton
                    anchors.horizontalCenter: parent.horizontalCenter
                    implicitWidth: 260
                    height: 56
                    text: root.tr("finish")
                    background: Rectangle {
                        color: finishButton.pressed ? Config.get("color_accent_pressed") || "#17736c" : Config.get("color_accent") || "#21a69b"
                        radius: 28
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#ffffff"
                        font.pixelSize: 16
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: root.showStep(3)
                }
            }
        }

        // ── Step 3: CHECK ───────────────────────────────────────
        Item {
            Column {
                anchors.centerIn: parent
                width: Math.min(parent.width - 60, 620)
                spacing: 18

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: "qrc:/images/android/calibrate_standing_image.png"
                    sourceSize.height: 120
                    sourceSize.width: 200
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.tr("check_desc")
                    color: Config.get("color_accent") || "#21a69b"
                    font.pixelSize: 14
                    font.bold: true
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 20

                    HandButton {
                        id: testButton
                        implicitWidth: 190
                        height: root.buttonHeight
                        text: root.tr("test_movement")
                        background: Rectangle {
                            color: testButton.pressed ? Config.get("color_accent_pressed") || "#17736c" : Config.get("color_accent") || "#21a69b"
                            radius: 28
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#ffffff"
                            font.pixelSize: 16
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: root.testMovement()
                    }

                    HandButton {
                        id: restartButton
                        implicitWidth: 190
                        height: root.buttonHeight
                        text: root.tr("restart")
                        background: Rectangle {
                            color: restartButton.pressed ? Config.get("color_warning_pressed") || "#d35400" : Config.get("color_warning") || "#e67e22"
                            radius: 28
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#ffffff"
                            font.pixelSize: 16
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            root.resetToNeutral()
                            root.showStep(1)
                        }
                    }

                    HandButton {
                        id: confirmButton
                        implicitWidth: 190
                        height: root.buttonHeight
                        text: root.tr("confirm")
                        background: Rectangle {
                            color: confirmButton.pressed ? Config.get("color_primary_pressed") || "#1c3a1c" : Config.get("color_primary") || "#2d5a2d"
                            radius: 28
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#ffffff"
                            font.pixelSize: 16
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: root.confirmSave()
                    }
                }
            }
        }
    }
}