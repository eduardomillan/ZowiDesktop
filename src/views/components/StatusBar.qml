// Connection status bar shown at the top of the screens. Thin adapter: it maps
// the global `Robot` and `Session` context properties onto StatusBarView, which
// does the drawing (face icon, name, state, chips, detail panel).
// See docs/project/STATUSBAR_HOWTO.md.
import QtQuick 2.15
import QtQuick.Window 2.15

StatusBarView {
    id: root

    // Saved (registered) Zowi. `Session` offers load functions, not bindable
    // properties, so they are refreshed on the signals below.
    property string savedName: ""
    property string savedAddress: ""
    property string savedTransport: ""
    // Current ranking player and total score (hidden when the ranking is off
    // or there is no player yet).
    property string rankingPlayer: ""
    property int rankingScore: 0

    function refresh() {
        savedName = Session.loadActiveZowiName() || ""
        resetFlag = Session.getString("activeZowiReset") !== ""
        keyboardControl = Session.getString("keyboardGlobalControl", Config.get("keyboard_global_control")) === "true"
        gamepadGlobal = Session.getString("gamepadGlobalControl", Config.get("gamepad_global_control")) === "true"
        savedAddress = Session.loadActiveZowiDeviceAddress() || ""
        savedTransport = Session.loadActiveZowiTransport() || ""
        rankingPlayer = (Ranking.enabled && Config.get("status_bar_show_player") !== "false")
            ? Ranking.activePlayerName() : ""
        rankingScore = rankingPlayer !== "" ? Ranking.activePlayerTotal() : 0
    }
    Component.onCompleted: refresh()

    // Set by Settings > Reset Zowi; cleared when the robot starts again (its
    // name goes from "$" to "#") or is renamed. Forgetting Zowi removes it too.
    property bool resetFlag: false
    startupConnect: Robot.startupConnect
    factoryReset: resetFlag || (Robot.connected && Robot.deviceName === "$")
    Connections {
        target: Robot
        function onDeviceChanged() {
            if (Robot.connected && Robot.deviceName === "#" && Session.getString("activeZowiReset") !== "")
                Session.saveString("activeZowiReset", "")
        }
    }

    // Game controller plugged in (🎮 chip next to the keyboard one).
    gamepadConnected: typeof Gamepad !== "undefined" && Gamepad.connected
    gamepadName: typeof Gamepad !== "undefined" ? Gamepad.name : ""

    connected: Robot.connected
    connecting: Robot.connecting
    demo: Robot.situation === Robot.SituationDemo
    standby: Robot.situation === Robot.SituationStandby
    transportLost: Robot.situation === Robot.SituationTransportLost
    usbMismatch: Robot.usbMismatch === true
    hasSaved: savedAddress !== ""
    // "$" (factory) should never be a robot's name: show "Zowinin" if it happens.
    // "#" (not baptized) shows as "Unknown" until the app names it (see main.qml).
    function shownName(n) {
        if (n === "$") return "Zowinin"
        if (n === "#") return Translator.translate("StatusBar.qml", "unknown_name")
        return n
    }
    name: shownName(connected
          ? ((Robot.deviceName === "#" || Robot.deviceName === "$") ? Robot.deviceName
                                                                    : (Robot.deviceName || savedName || ""))
          : savedName)
    mac: connected ? (Robot.deviceAddress || "") : savedAddress
    battery: Robot.battery !== undefined ? Robot.battery : -1
    lowBatteryThreshold: Robot.lowBatteryThreshold !== undefined ? Robot.lowBatteryThreshold : 50
    lowBatteryTime: lowBatterySince ? Qt.formatTime(lowBatterySince, "HH:mm") : ""
    transport: connected
        ? (Robot.activeTransport === Robot.TransportUsb ? "usb" : "bt")
        : (savedTransport === "usb" ? "usb" : "bt")
    appId: connected ? (Robot.appId || "") : ""
    playerName: rankingPlayer
    playerScore: rankingScore
    // The ranking opens from the player chip, but not in the middle of a game round.
    readonly property bool gameRunning:
        (typeof ZowiDice !== "undefined" && (ZowiDice.state === ZowiDice.stateShowingSequence
                                              || ZowiDice.state === ZowiDice.stateWaitingForUser))
        || (typeof Mouths !== "undefined" && (Mouths.state === Mouths.stateRoundActive
                                               || Mouths.state === Mouths.stateRoundSolved))
    playerClickable: !gameRunning
    onPlayerClicked: statusRanking.showList()
    RankingDialog {
        id: statusRanking
        onClosed: refresh()
    }

    // Optional configuration files (see CONFIG_HOWTO.md).
    systemConfig: Config.systemConfigFound
    userConfig: Config.userConfigFound
    userConfigIgnored: Config.userConfigFound && !Config.userConfigActive

    canDisconnect: !Robot.restoring
    // Disconnecting asks first (a hard-to-undo action for a child).
    onDisconnectClicked: disconnectConfirm.active = true
    ConfirmOverlay {
        id: disconnectConfirm
        parent: root.Window.contentItem   // the whole window, not just the status bar
        anchors.fill: parent
        titleText: Translator.translate("StatusBar.qml", "disconnect_confirm")
        confirmText: Translator.translate("StatusBar.qml", "disconnect_confirm_yes")
        cancelText: Translator.translate("StatusBar.qml", "disconnect_confirm_no")
        onConfirmed: Robot.userDisconnect()
    }

    // Ten quick clicks on the MAC open the administration shortcuts (TN22), only
    // when achievements_allow_shortcuts is on (otherwise the seventh says they are off).
    adminAllowed: Achievements.shortcutsAllowed
    adminLocks: Config.adminLocks
    onAdminShortcutsRequested: adminShortcuts.active = true
    AdminShortcutsDialog {
        id: adminShortcuts
        parent: root.Window.contentItem   // the whole window, not just the status bar
        anchors.fill: parent
    }

    // Ctrl+Alt+click on the system / user config chip: the keys of that file.
    onConfigKeysRequested: function(layer) { configKeys.show(layer) }
    ConfigKeysDialog {
        id: configKeys
        parent: root.Window.contentItem   // the whole window, not just the status bar
        anchors.fill: parent
    }

    // Connect / Reconnect over the transport the Zowi was registered with.
    onReconnectClicked: {
        if (savedTransport === "usb") Robot.connectUsb()
        else Robot.connectToDevice(savedAddress)
    }

    // When the battery last went low this session (the robot re-arms the
    // warning after a recovery or a disconnect, so this is the latest one).
    property var lowBatterySince: null
    Connections {
        target: Robot
        function onLowBatteryDetected(level) { root.lowBatterySince = new Date() }
    }
    Connections {
        target: Session
        function onSessionChanged() { root.refresh() }
    }
    Connections {
        target: Ranking
        function onRankingChanged() { root.refresh() }
    }
}
