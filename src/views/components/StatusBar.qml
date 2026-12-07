// Connection status bar shown at the top of the screens. Thin adapter: it maps
// the global `Robot` and `Session` context properties onto StatusBarView, which
// does the drawing (face icon, name, state, chips, detail panel).
// See docs/project/STATUSBAR_HOWTO.md.
import QtQuick 2.15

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
        savedAddress = Session.loadActiveZowiDeviceAddress() || ""
        savedTransport = Session.loadActiveZowiTransport() || ""
        rankingPlayer = (Ranking.enabled && Config.get("status_bar_show_player") !== "false")
            ? Ranking.activePlayerName() : ""
        rankingScore = rankingPlayer !== "" ? Ranking.activePlayerTotal() : 0
    }
    Component.onCompleted: refresh()

    connected: Robot.connected
    connecting: Robot.connecting
    demo: Robot.situation === Robot.SituationDemo
    standby: Robot.situation === Robot.SituationStandby
    transportLost: Robot.situation === Robot.SituationTransportLost
    usbMismatch: Robot.usbMismatch === true
    hasSaved: savedAddress !== ""
    name: connected ? (savedName || Robot.deviceName || "") : savedName
    mac: connected ? (Robot.deviceAddress || "") : savedAddress
    battery: Robot.battery !== undefined ? Robot.battery : -1
    lowBatteryThreshold: Robot.lowBatteryThreshold !== undefined ? Robot.lowBatteryThreshold : 50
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
    onDisconnectClicked: Robot.userDisconnect()

    // Connect / Reconnect over the transport the Zowi was registered with.
    onReconnectClicked: {
        if (savedTransport === "usb") Robot.connectUsb()
        else Robot.connectToDevice(savedAddress)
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
