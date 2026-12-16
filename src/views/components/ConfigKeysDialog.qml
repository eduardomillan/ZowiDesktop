import QtQuick 2.15
import QtQuick.Controls 2.15

// Keys of a configuration file (system or user), for administrators: the status
// bar opens it with Ctrl+Alt+click on the 🖥️ (system) or 👤 (user) chip. It lists
// what the file says, key by key, and whether each value is in effect
// (Config.fileEntries). Read only; the file is read again each time it opens, but
// the app still works with the values it read at start-up. Same in-window style
// as AdminShortcutsDialog (no window-type popup: Wayland). Escape closes it.
Item {
    id: root
    visible: root.active
    z: 100
    focus: root.active

    property bool active: false
    property string fileLayer: "system"    // "system" or "user"
    property var entries: []
    property string path: ""

    function tr(source) { return Translator.translate("StatusBar.qml", source) }

    function show(which) {
        fileLayer = which
        entries = Config.fileEntries(which)
        path = Config.filePath(which)
        active = true
        forceActiveFocus()
    }

    // Note after the value: why it does not apply (nothing when it is in effect).
    function stateNote(entry) {
        var notes = []
        if (entry.state === "overridden") notes.push(tr("config_keys_overridden"))
        else if (entry.state === "ignored") notes.push(tr("config_keys_ignored"))
        if (!entry.known) notes.push(tr("config_keys_unknown"))
        return notes.join(" · ")
    }

    Keys.onEscapePressed: root.active = false

    // Scrim: dims the screen and blocks clicks behind the dialog.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.AllButtons
        onClicked: {}
        Rectangle {
            anchors.fill: parent
            color: Theme.scrim
            opacity: 0.25
        }
    }

    Rectangle {
        id: box
        anchors.centerIn: parent
        width: Math.round(Math.min(parent.width * 0.9, 560))
        // Everything but the list; the list takes the rest and scrolls when long.
        readonly property real fixedPart: title.height + pathText.height
            + (offNote.visible ? offNote.height + column.spacing : 0)
            + closeRow.height + 3 * column.spacing
        height: Math.min(parent.height * 0.85, fixedPart + rows.implicitHeight + 48)
        radius: 20
        color: Theme.surface
        border.color: Theme.accent
        border.width: 2

        Column {
            id: column
            x: 24
            y: 24
            width: parent.width - 48
            spacing: 10

            Text {
                id: title
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: root.tr(root.fileLayer === "user" ? "config_keys_title_user" : "config_keys_title_system")
                color: Theme.primary
                font.pixelSize: 18
                font.bold: true
            }
            Text {
                id: pathText
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WrapAnywhere
                text: root.path
                color: Theme.textSecondary
                font.pixelSize: 12
            }
            // The whole user file is switched off by the system (allow_user_config).
            Text {
                id: offNote
                width: parent.width
                visible: root.fileLayer === "user" && !Config.userConfigActive
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: root.tr("config_keys_user_off")
                color: Theme.warning
                font.pixelSize: 13
                font.bold: true
            }

            Flickable {
                id: listArea
                width: parent.width
                height: Math.max(0, box.height - 48 - box.fixedPart)
                contentHeight: rows.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar { policy: listArea.contentHeight > listArea.height ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded }

                // Column + Repeater, not a ListView (short list; see AGENTS.md, Qt 6.9).
                Column {
                    id: rows
                    width: listArea.width - 14
                    spacing: 6

                    Text {
                        width: parent.width
                        visible: root.entries.length === 0
                        horizontalAlignment: Text.AlignHCenter
                        text: root.tr("config_keys_empty")
                        color: Theme.textSecondary
                        font.pixelSize: 14
                    }

                    Repeater {
                        model: root.entries
                        delegate: Column {
                            width: rows.width
                            spacing: 1
                            readonly property bool applies: modelData.state === "active"

                            Text {
                                width: parent.width
                                wrapMode: Text.WrapAnywhere
                                text: modelData.key + " = " + modelData.value
                                color: parent.applies ? Theme.primary : Theme.textSecondary
                                font.pixelSize: 14
                                font.bold: parent.applies
                                font.strikeout: modelData.state === "ignored"
                            }
                            Text {
                                width: parent.width
                                visible: text !== ""
                                wrapMode: Text.WordWrap
                                text: root.stateNote(modelData)
                                color: modelData.known ? Theme.textSecondary : Theme.warning
                                font.pixelSize: 12
                                font.italic: true
                            }
                        }
                    }
                }
            }

            Item {
                id: closeRow
                width: parent.width
                height: 46
                HandButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 150
                    height: 46
                    text: root.tr("admin_close")
                    background: Rectangle {
                        color: Theme.accent
                        radius: height / 2
                    }
                    contentItem: Text {
                        text: parent.text
                        color: Theme.textInverse
                        font.pixelSize: 15
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: root.active = false
                }
            }
        }
    }
}
