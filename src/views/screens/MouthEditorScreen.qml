// MouthEditorScreen: mouth editor. Draw Zowi's mouth dot-by-dot on a 6x5 LED
// grid; every change is sent live to the robot as an L command (same wire
// semantics as ZowiAppReborn's MouthsEditor: 30 grid cells become the 32-bit
// binary pattern "L 00<30bits>\r"). Footer offers "clear all" / "select all".
// The grid itself lives in the shared component MouthGrid.qml (also used by
// the "Pintabocas" game); this screen only adds the live-send + footer.
import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

ScreenTemplate {
    id: root
    screenName: "MouthEditorScreen"
    title: tr("title")
    subtitle: tr("subtitle")
    showBackButton: true
    footerHeight: 0

    // The identity poll (E/I/B burst) drains the robot's command queue and can
    // delay/interrupt the live mouth updates — pause it while editing.
    Component.onCompleted: Robot.setDataPollingEnabled(false)
    Component.onDestruction: Robot.setDataPollingEnabled(true)

    // Responsive grid size – similar to the Pintabocas game.
    // The cell size is derived from the content area (parent) so the 6×5 grid
    // always fits the window without overlapping other UI elements.
    // Clamped between 26 px and 50 px, the same limits used in the game.
    readonly property real drawCellSize: {
        // While StackView pops the screen its parent is null for a moment:
        // the screen is no longer shown, so any size will do (reading
        // null.width warned in the log).
        if (!parent)
            return 50
        // Horizontal: leave ~128 px total margin (left+right+spacing).
        var cFromWidth = (parent.width - 128) / 6
        // Vertical: reserve space for title/subtitle, pattern column and
        // buttons (approximately 200 px). Adjust as needed for exact layout.
        var cFromHeight = (parent.height - 200) / 5
        return Math.round(Math.max(26, Math.min(50, Math.min(cFromWidth, cFromHeight))))
    }

    function tr(source) { return Translator.translate("MouthEditorScreen.qml", source) }

    // Live-send: every grid change (patternChanged) rebuilds the 32-bit mouth
    // pattern and pushes it to the robot.
    function sendGrid() {
        if (Robot.connected) {
            var cmd = Commands.mouth(grid.matrix)
            Robot.sendData(cmd)
            Achievements.mouthSent(cmd)
            console.log("[MouthEditorScreen] sent: " + cmd.trim())
        }
    }

    function clearAll() {
        grid.clearAll()
        console.log("[MouthEditorScreen] clear all")
    }

    function selectAll() {
        grid.selectAll()
        console.log("[MouthEditorScreen] select all")
    }

    MouthGrid {
        id: grid
        cellSize: root.drawCellSize
        anchors {
            horizontalCenter: parent.horizontalCenter
            verticalCenter: parent.verticalCenter
            verticalCenterOffset: -75
        }
        onPatternChanged: sendGrid()
    }

    // Bit-pattern display below the grid (copyable)
    Column {
        id: patternColumn
        anchors {
            horizontalCenter: parent.horizontalCenter
            top: grid.bottom
            topMargin: 12
        }
        spacing: 4

        // Informative label (i18n)
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.tr("pattern_label")
            color: Theme.primary
            font.pixelSize: 13
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        // Pattern text with white background
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: patternText.implicitWidth + 24
            height: patternText.implicitHeight + 12
            color: Theme.surface
            radius: 6
            border.color: Theme.primary
            border.width: 1

            TextEdit {
                id: patternText
                anchors.centerIn: parent
                text: grid.patternBits
                color: Theme.primary
                font.family: "monospace"
                font.pixelSize: 14
                horizontalAlignment: TextEdit.AlignHCenter
                verticalAlignment: TextEdit.AlignVCenter
                readOnly: true
                selectByMouse: true
            }
        }

        // Buttons below pattern text with 10% window height spacing
        Item {
            width: 1
            height: Math.min(root.height * 0.1, 24)
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 20

            HandButton {
                id: clearBtn
                implicitWidth: 170
                height: 44
                text: Config.btn("🗑️", root.tr("clear_all"))

                contentItem: Text {
                    text: parent.text
                    color: Theme.textInverse
                    font.bold: true
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    radius: 22
                    color: clearBtn.pressed ? Theme.error : Theme.danger
                }

                onClicked: root.clearAll()
            }

            HandButton {
                id: selectAllBtn
                implicitWidth: 170
                height: 44
                text: Config.btn("☑️", root.tr("select_all"))

                contentItem: Text {
                    text: parent.text
                    color: Theme.textInverse
                    font.bold: true
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    radius: 22
                    color: selectAllBtn.pressed ? Theme.primaryPressed : Theme.primary
                }

                onClicked: root.selectAll()
            }
        }
    }
}