// GestureSelectorContent: reusable gesture-selection grid, extracted from GestureScreen.qml
// for use in both full-screen ScreenTemplate and Dialog modes.
import QtQuick 2.15
import QtQuick.Controls 2.15

Item {
    id: root

    signal gestureSelected(string name)

    function tr(source) { return Translator.translate("GestureScreen.qml", source) }
    function send(cmd) { if (Robot.connected) Robot.sendData(cmd) }

    Component.onCompleted: Robot.setDataPollingEnabled(false)
    Component.onDestruction: Robot.setDataPollingEnabled(true)

    property string selectedGesture: ""
    property bool executePreviewed: true  // Whether to execute gesture immediately when selected (false in timeline editors)

    readonly property var gestureIdByName: ({
        "Happy": Commands.GestureHappy, "SuperHappy": Commands.GestureSuperHappy,
        "Sad": Commands.GestureSad, "Sleeping": Commands.GestureSleeping,
        "Fart": Commands.GestureFart, "Confused": Commands.GestureConfused,
        "Love": Commands.GestureLove, "Angry": Commands.GestureAngry,
        "Fretful": Commands.GestureFretful, "Magic": Commands.GestureMagic,
        "Wave": Commands.GestureWave,
        "Victory": Commands.GestureVictory, "Fail": Commands.GestureFail
    })

    // Gestures that an achievement unlocks (same as the Android app: the other
    // four, Happy, Sad, Victory and Fail, are always available). Locked only
    // while the achievements layer locks content.
    readonly property var achievementByName: ({
        "SuperHappy": "super_happy", "Sleeping": "sleepy", "Fart": "fart",
        "Confused": "confused", "Love": "in_love", "Angry": "angry",
        "Fretful": "anxious", "Magic": "magic", "Wave": "wave"
    })
    function isLocked(name) {
        var id = achievementByName[name]
        return id !== undefined && Achievements.locking && Achievements.unlockedIds.indexOf(id) < 0
    }

    readonly property var gestureOptions: [
        { name: "Happy",      normal: "qrc:/images/android/animation_happy_button.png",       pressed: "qrc:/images/android/pressed_animation_happy_button.png" },
        { name: "SuperHappy", normal: "qrc:/images/android/animation_super_happy_button.png",  pressed: "qrc:/images/android/pressed_animation_super_happy_button.png" },
        { name: "Sad",        normal: "qrc:/images/android/animation_sad_button.png",          pressed: "qrc:/images/android/pressed_animation_sad_button.png" },
        { name: "Sleeping",   normal: "qrc:/images/android/animation_sleppy_button.png",       pressed: "qrc:/images/android/pressed_animation_sleppy_button.png" },
        { name: "Fart",       normal: "qrc:/images/android/animation_fart_button.png",         pressed: "qrc:/images/android/pressed_animation_fart_button.png" },
        { name: "Confused",   normal: "qrc:/images/android/animation_confused_button.png",     pressed: "qrc:/images/android/pressed_animation_confused_button.png" },
        { name: "Love",       normal: "qrc:/images/android/animation_in_love_button.png",      pressed: "qrc:/images/android/pressed_animation_in_love_button.png" },
        { name: "Angry",      normal: "qrc:/images/android/animation_angry_button.png",        pressed: "qrc:/images/android/pressed_animation_angry_button.png" },
        { name: "Fretful",    normal: "qrc:/images/android/animation_anxious_button.png",      pressed: "qrc:/images/android/pressed_animation_anxious_button.png" },
        { name: "Magic",      normal: "qrc:/images/android/animation_magic_button.png",        pressed: "qrc:/images/android/pressed_animation_magic_button.png" },
        { name: "Wave",       normal: "qrc:/images/android/animation_wave_button.png",         pressed: "qrc:/images/android/pressed_animation_wave_button.png" },
        { name: "Victory",    normal: "qrc:/images/android/animation_victory_button.png",      pressed: "qrc:/images/android/pressed_animation_victory_button.png" },
        { name: "Fail",       normal: "qrc:/images/android/animation_fail_button.png",         pressed: "qrc:/images/android/pressed_animation_fail_button.png" }
    ]

    function selectGesture(name) {
        var id = gestureIdByName[name]
        if (id === undefined) return
        selectedGesture = name
        if (executePreviewed) {
            send(Commands.gestureById(id))
            console.log("[GestureScreen] " + name + " -> H command sent")
        }
        gestureSelected(name)
    }

    // Sending a gesture needs the robot; in the Timeline editors (executePreviewed false) it does not.
    readonly property bool noRobot: executePreviewed && !Robot.connected

    IconGrid {
        id: grid
        anchors.fill: parent
        anchors.margins: 16
        model: root.gestureOptions

        delegate: Item {
            width: grid.cellW
            height: grid.cellH

            Column {
                anchors.centerIn: parent
                spacing: 4

                // The padlock is a sibling of the dimmed image so it keeps its colour.
                Item {
                    width: grid.iconSize
                    height: grid.iconSize
                    anchors.horizontalCenter: parent.horizontalCenter
                    readonly property bool locked: root.isLocked(modelData.name)

                    Image {
                        id: gestureImg
                        anchors.fill: parent
                        source: modelData.normal
                        sourceSize: Qt.size(grid.iconSize * 2, grid.iconSize * 2)
                        fillMode: Image.PreserveAspectFit
                        opacity: (parent.locked || root.noRobot) ? Config.dimOpacity : 1.0

                        MouseArea {
                            cursorShape: (parent.parent.locked || root.noRobot) ? Qt.ForbiddenCursor : Qt.PointingHandCursor
                            anchors.fill: parent
                            onPressed: {
                                if (parent.parent.locked) {
                                    Achievements.showLockedHint(root.achievementByName[modelData.name])
                                    return
                                }
                                if (root.noRobot) return
                                gestureImg.source = modelData.pressed
                            }
                            onReleased: {
                                if (parent.parent.locked || root.noRobot) return
                                gestureImg.source = modelData.normal
                                root.selectGesture(modelData.name)
                            }
                        }
                    }

                    LockBadge { visible: parent.locked }
                }

                Text {
                    text: modelData.name
                    color: Theme.primary
                    font.pixelSize: Math.max(9, grid.iconSize * 0.16)
                    horizontalAlignment: Text.AlignHCenter
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: grid.cellW
                    elide: Text.ElideRight
                }
            }
        }
    }
}
