import QtQuick 2.15
import QtQuick.Controls 2.15

// Button that shows the pointing-hand cursor on hover. Drop-in replacement for
// Button: same properties, signals and styling hooks. The MouseArea only sets
// the cursor (no buttons accepted), so clicks still reach the Button itself, and
// a disabled button keeps the normal arrow (a disabled item gets no hover).
// Every HandButton also gets the app-wide pressed feedback (PressEffect).
Button {
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.NoButton
        cursorShape: Qt.PointingHandCursor
    }
    PressEffect {
        active: parent.down
        cornerRadius: (parent.background && parent.background.radius !== undefined)
                      ? parent.background.radius : 0
    }
}
