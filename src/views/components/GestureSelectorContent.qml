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
    property real iconSize: 80
    property real cellSpacing: 20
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

    Item {
        anchors {
            horizontalCenter: parent.horizontalCenter
            verticalCenter: parent.verticalCenter
        }
        width: parent.width * 0.8
        height: parent.height

        clip: true

        Flow {
            anchors.centerIn: parent
            width: parent.width
            spacing: root.cellSpacing

            Repeater {
                model: root.gestureOptions

                Rectangle {
                    width: root.iconSize + 8
                    height: root.iconSize + 24
                    color: "transparent"

                    Column {
                        anchors.centerIn: parent
                        spacing: 4

                        Image {
                            id: gestureImg
                            width: root.iconSize
                            height: root.iconSize
                            source: modelData.normal
                            sourceSize: Qt.size(root.iconSize * 2, root.iconSize * 2)
                            fillMode: Image.PreserveAspectFit
                            anchors.horizontalCenter: parent.horizontalCenter

                            MouseArea {
                                cursorShape: Qt.PointingHandCursor
                                anchors.fill: parent
                                onPressed: gestureImg.source = modelData.pressed
                                onReleased: {
                                    gestureImg.source = modelData.normal
                                    root.selectGesture(modelData.name)
                                }
                            }
                        }

                        Text {
                            text: modelData.name
                            color: Config.get("color_primary") || "#2d5a2d"
                            font.pixelSize: Math.max(9, root.iconSize * 0.16)
                            horizontalAlignment: Text.AlignHCenter
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: root.iconSize + 8
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
}
