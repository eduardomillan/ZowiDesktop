// MouthSelectorContent: reusable mouth-selection grid, extracted from MouthScreen.qml
// for use in both full-screen ScreenTemplate and Dialog modes.
import QtQuick 2.15
import QtQuick.Controls 2.15

Item {
    id: root

    signal mouthSelected(string name)

    function tr(source) { return Translator.translate("MouthScreen.qml", source) }
    function send(cmd) { if (Robot.connected) Robot.sendData(cmd) }

    Component.onCompleted: Robot.setDataPollingEnabled(false)
    Component.onDestruction: Robot.setDataPollingEnabled(true)

    property string selectedMouth: ""
    property bool executePreviewed: true  // Whether to execute mouth immediately when selected (false in timeline editors)

    readonly property var mouthIdByName: ({
        "Smile": Commands.MouthSmile, "HappyOpen": Commands.MouthHappyOpen,
        "HappyClosed": Commands.MouthHappyClosed,
        "Heart": Commands.MouthHeart, "BigSurprise": Commands.MouthBigSurprise,
        "SmallSurprise": Commands.MouthSmallSurprise, "TongueOut": Commands.MouthTongueOut,
        "Vamp1": Commands.MouthVamp1, "Vamp2": Commands.MouthVamp2,
        "LineMouth": Commands.MouthLineMouth, "Confused": Commands.MouthConfused,
        "DiagLeft": Commands.MouthDiagonal, "Sad": Commands.MouthSad,
        "SadOpen": Commands.MouthSadOpen, "SadClosed": Commands.MouthSadClosed,
        "Ok": Commands.MouthOk, "X": Commands.MouthX,
        "Interrogation": Commands.MouthInterrogation, "Thunder": Commands.MouthThunder,
        "Culito": Commands.MouthCulito, "Angry": Commands.MouthAngry
    })
    readonly property int reverseDiagonalMatrix: Commands.MouthReverseDiagonal

    readonly property var mouthOptions: [
        { name: "Smile",         normal: "qrc:/images/android/smile_button.png",         pressed: "qrc:/images/android/pressed_smile_button.png" },
        { name: "HappyOpen",     normal: "qrc:/images/android/happy_open_button.png",     pressed: "qrc:/images/android/pressed_happy_open_button.png" },
        { name: "HappyClosed",   normal: "qrc:/images/android/happy_closed_button.png",   pressed: "qrc:/images/android/pressed_happy_closed_button.png" },
        { name: "Heart",         normal: "qrc:/images/android/heart_button.png",          pressed: "qrc:/images/android/pressed_heart_button.png" },
        { name: "BigSurprise",   normal: "qrc:/images/android/big_surprise_button.png",   pressed: "qrc:/images/android/pressed_big_surprise_button.png" },
        { name: "SmallSurprise", normal: "qrc:/images/android/small_surprise_button.png", pressed: "qrc:/images/android/pressed_small_surprise_button.png" },
        { name: "TongueOut",     normal: "qrc:/images/android/tongue_out_button.png",     pressed: "qrc:/images/android/pressed_tongue_out_button.png" },
        { name: "Vamp1",         normal: "qrc:/images/android/vamp1_button.png",          pressed: "qrc:/images/android/pressed_vamp1_button.png" },
        { name: "Vamp2",         normal: "qrc:/images/android/vamp2_button.png",          pressed: "qrc:/images/android/pressed_vamp2_button.png" },
        { name: "LineMouth",     normal: "qrc:/images/android/line_mouth_button.png",     pressed: "qrc:/images/android/pressed_line_mouth_button.png" },
        { name: "Confused",      normal: "qrc:/images/android/confused_button.png",       pressed: "qrc:/images/android/pressed_confused_button.png" },
        { name: "DiagLeft",      normal: "qrc:/images/android/diagonal_reverse_button.png", pressed: "qrc:/images/android/pressed_diagonal_reverse_button.png" },
        { name: "DiagRight",     normal: "qrc:/images/android/diagonal_button.png",       pressed: "qrc:/images/android/pressed_diagonal_button.png" },
        { name: "Sad",           normal: "qrc:/images/android/sad_button.png",            pressed: "qrc:/images/android/pressed_sad_button.png" },
        { name: "SadOpen",       normal: "qrc:/images/android/sad_open_button.png",       pressed: "qrc:/images/android/pressed_sad_open_button.png" },
        { name: "SadClosed",     normal: "qrc:/images/android/sad_closed_button.png",     pressed: "qrc:/images/android/pressed_sad_closed_button.png" },
        { name: "Ok",            normal: "qrc:/images/android/ok_mouth_button.png",       pressed: "qrc:/images/android/pressed_ok_mouth_button.png" },
        { name: "X",             normal: "qrc:/images/android/x_mouth_button.png",        pressed: "qrc:/images/android/pressed_x_mouth_button.png" },
        { name: "Interrogation", normal: "qrc:/images/android/interrogation_button.png",  pressed: "qrc:/images/android/pressed_interrogation_button.png" },
        { name: "Thunder",       normal: "qrc:/images/android/thunder_button.png",        pressed: "qrc:/images/android/pressed_thunder_button.png" },
        { name: "Culito",        normal: "qrc:/images/android/culito_button.png",         pressed: "qrc:/images/android/pressed_culito_button.png" },
        { name: "Angry",         normal: "qrc:/images/android/angry_button.png",          pressed: "qrc:/images/android/pressed_angry_button.png" }
    ]

    function selectMouth(name) {
        var cmd
        if (name === "DiagRight") {
            cmd = Commands.mouth(root.reverseDiagonalMatrix)
        } else {
            var id = mouthIdByName[name]
            if (id === undefined) return
            cmd = Commands.mouthById(id)
        }
        selectedMouth = name
        if (executePreviewed) {
            send(cmd)
            if (Robot.connected) Achievements.mouthSent(cmd)
            console.log("[MouthScreen] " + name + " -> L command sent")
        }
        mouthSelected(name)
    }

    // Sending a mouth needs the robot; in the Timeline editors (executePreviewed false) it does not.
    readonly property bool noRobot: executePreviewed && !Robot.connected

    IconGrid {
        id: grid
        anchors.fill: parent
        anchors.margins: 16
        model: root.mouthOptions

        delegate: Item {
            width: grid.cellW
            height: grid.cellH

            Column {
                anchors.centerIn: parent
                spacing: 4

                Image {
                    id: mouthImg
                    width: grid.iconSize
                    height: grid.iconSize
                    source: modelData.normal
                    opacity: root.noRobot ? Config.dimOpacity : 1.0
                    sourceSize: Qt.size(grid.iconSize * 2, grid.iconSize * 2)
                    fillMode: Image.PreserveAspectFit
                    anchors.horizontalCenter: parent.horizontalCenter

                    MouseArea {
                        cursorShape: root.noRobot ? Qt.ForbiddenCursor : Qt.PointingHandCursor
                        anchors.fill: parent
                        onPressed: if (!root.noRobot) mouthImg.source = modelData.pressed
                        onReleased: {
                            if (root.noRobot) return
                            mouthImg.source = modelData.normal
                            root.selectMouth(modelData.name)
                        }
                    }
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
