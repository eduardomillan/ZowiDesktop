import QtQuick 2.15

// GlobalKeyControl: drive the robot with the keyboard, or with a game controller,
// from screens other than the Gamepad (Settings options "Control Zowi with the
// keyboard / a game controller from any screen"; main.qml has one instance for each).
// It only sees the keys that the focused control did not use, so text fields stay
// untouched. It acts on the screens in `allowedScreens` only (never in games,
// projects, the wizard or while a dialog is open), and without a robot it does
// nothing at all. Keys arrive as events (handlePressed); controller buttons as
// tokens (pressToken / releaseId).
Item {
    id: root

    // Screen currently shown (its `screenName`) and whether a dialog/popup is open.
    property string screenName: ""
    property bool blocked: false
    // Session key of the person's choice and the config key behind its default.
    property string sessionKey: "keyboardGlobalControl"
    property string configKey: "keyboard_global_control"
    readonly property var allowedScreens: ["HomeScreen", "SettingsScreen", "SoundsScreen",
                                           "MouthScreen", "GestureScreen"]
    // The person's choice (Settings), saved in the session; the config key is the default.
    property bool userEnabled: Session.getString(sessionKey, Config.get(configKey)) === "true"
    readonly property bool active: userEnabled && !blocked && Robot.connected
                                   && allowedScreens.indexOf(screenName) >= 0

    // Text for the notice of each key pressed (main.qml shows it in the message bar).
    signal keyNotice(string text)
    signal keyIcon(string source)   // button to show big (KeyEffect)
    function tr(key) { return Translator.translate("PadScreen.qml", key) }

    property int speed: 1000
    property string heldId: ""   // "key:<code>" or "pad:<token>"
    property string command: ""

    KeyActions { id: actions }

    Timer {
        id: repeat
        interval: 200
        repeat: true
        onTriggered: if (root.command !== "" && Robot.connected) Robot.sendData(root.command)
    }

    function release() {
        if (heldId === "") return
        heldId = ""
        command = ""
        repeat.stop()
        Robot.setDataPollingEnabled(true)
        if (Robot.connected) Robot.sendData(Commands.stop())
    }
    onActiveChanged: if (!active) release()

    // Called by main.qml for every key nobody else used.
    function handlePressed(event) {
        if (!active || event.isAutoRepeat) return
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) return
        var token = actions.tokenFor(event)
        if (token === "") return
        event.accepted = true
        pressToken(token, "key:" + event.key)
    }
    function handleReleased(event) {
        if (event.isAutoRepeat) return
        if (releaseId("key:" + event.key)) event.accepted = true
    }

    // A token from a key or a controller button; `id` names it, so only the same
    // key or button lets it go.
    function pressToken(token, id) {
        if (!active) return
        if (token === "speed_up" || token === "speed_down") {
            var order = [2000, 1000, 700]
            var i = order.indexOf(speed) + (token === "speed_up" ? 1 : -1)
            speed = order[Math.max(0, Math.min(2, i))]
            keyIcon(actions.speedIcon(speed))
            keyNotice(tr("key_speed").arg(tr(speed === 2000 ? "speed_slow" : (speed === 1000 ? "speed_medium" : "speed_fast"))))
            return
        }
        if (heldId !== "") return
        var action = actions.actionFor(token, speed)
        if (!action) return
        if (actions.isLocked(action)) { Achievements.showLockedHint(action.ach); return }
        heldId = id
        keyNotice(tr(action.nameKey))
        if (action.icon) keyIcon(action.icon)
        command = action.cmd
        Robot.setDataPollingEnabled(false)
        Robot.sendData(command)
        repeat.start()
    }
    function releaseId(id) {
        if (id === "" || id !== heldId) return false
        release()
        return true
    }
}
