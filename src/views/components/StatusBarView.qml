// Status bar view: face icon + name/state on the left, chips on the right
// (battery, MAC, transport, firmware, Reconnect) and a detail panel on click.
// Pure presentation: it takes plain properties and knows nothing about `Robot`
// or `Session`; StatusBar.qml binds them. The preview screen
// (StatusBarPreviewScreen.qml) drives it directly to show every state.
// Design notes: docs/project/STATUSBAR_HOWTO.md.
import QtQuick 2.15
import QtQuick.Controls 2.15

Rectangle {
    id: root
    // Height from config.json (`status_bar_height`, default 64). Everything
    // inside is drawn for 48 px and scaled by `k`, so the contents follow it.
    readonly property int barHeight:
        Math.max(36, Math.min(96, parseInt(Config.get("status_bar_height")) || 64))
    readonly property real k: barHeight / 48
    height: barHeight

    function tr(source) { return Translator.translate("StatusBar.qml", source) }

    // ---- Inputs (mirror what Robot / Session expose) ----
    property bool connected: false
    property bool connecting: false
    property bool demo: false
    // Registered Zowi, manual start-up: not connected on purpose, waiting for Connect.
    property bool standby: false
    property bool transportLost: false
    // A different Zowi than the registered one answered on the USB cable (TB13).
    property bool usbMismatch: false
    property bool hasSaved: false
    property string name: ""
    property string mac: ""
    property int battery: -1
    property int lowBatteryThreshold: 50
    property string lowBatteryTime: ""   // "HH:mm" when the battery last went low ("" = unknown)
    property string transport: "bt"      // "bt" | "usb"
    property string appId: ""
    property string playerName: ""     // current ranking player ("" = hidden)
    property int playerScore: 0         // its total score
    property bool playerClickable: true // clicking the player chip opens the ranking
    // Ten quick clicks on the MAC chip ask for the administration shortcuts (TN22).
    // While `adminAllowed` is false the seventh click says that they are off instead.
    property bool adminAllowed: false
    signal adminShortcutsRequested()
    // Ctrl+Alt+click on the 🖥️ / 👤 chip: list the keys of that config file
    // ("system" / "user"), for administrators (ConfigKeysDialog).
    signal configKeysRequested(string layer)
    function isCtrlAlt(mouse) {
        return (mouse.modifiers & Qt.ControlModifier) !== 0 && (mouse.modifiers & Qt.AltModifier) !== 0
    }
    // Administration locks in effect ({ id, bySystem } maps, from Config.adminLocks):
    // listed at the end of the detail panel, in a quiet colour.
    property var adminLocks: []
    function adminLockOrigin(id) {
        for (var i = 0; i < adminLocks.length; ++i)
            if (adminLocks[i].id === id) return adminLocks[i].bySystem ? "system" : "default"
        return "default"
    }
    // Configuration layers in use (indicators at the end of the chips): the system
    // file in /etc, and the user file (greyed out when the system does not allow it).
    // Zowi was reset to factory state (name "$") and has not been switched on again yet.
    property bool factoryReset: false
    property bool startupConnect: false     // "connect at start-up" is on (🔌 chip)
    property bool keyboardControl: false   // keyboard control from any screen is on (⌨️ chip)
    property bool gamepadConnected: false  // a game controller is plugged in (🎮 chip)
    property bool gamepadGlobal: false     // ...and it works from any screen (Settings option)
    property string gamepadName: ""        // controller name, shown in the 🎮 tooltip
    property bool systemConfig: false
    property bool userConfig: false
    property bool userConfigIgnored: false
    readonly property string baseAppId: "ZOWI_BASE_v2"

    signal reconnectClicked()
    signal playerClicked()
    signal disconnectClicked()
    // The Zowi can be disconnected by the user now (not while firmware is being installed).
    property bool canDisconnect: false

    // The detail panel, exposed so previews/tests can open it.
    property alias detailsPopup: details

    // ---- Derived state ----
    // Same rule as RobotController::isBatteryLow().
    readonly property bool batteryLow: connected && battery >= 0 && battery < lowBatteryThreshold
    // Connected, but running a firmware that is not the base one.
    readonly property bool altered: connected && appId !== "" && appId !== baseAppId
    readonly property bool canReconnect: !connected && !connecting && !transportLost && hasSaved

    // Low battery wins over altered: it is the safety-relevant one.
    readonly property string face: demo ? "demo"
        : connecting ? "disconnected"
        : connected ? (batteryLow ? "low_battery" : (altered ? "altered" : "connected"))
        : "disconnected"

    readonly property color cBlue: Theme.fgConnecting
    readonly property color cError: Theme.error
    readonly property color cWarn: Theme.warning
    readonly property color cOk: Theme.primary
    readonly property color cGrey: Theme.fgDemo   // demo: the original grey face

    readonly property color fg: connecting ? cBlue
        : demo ? cOk
        : connected ? (batteryLow ? cError : (altered ? cWarn : cOk))
        : (transportLost || usbMismatch) ? cError : cGrey   // disconnected: neutral, like its grey face
    readonly property color textColor: Qt.darker(fg, 1.25)

    color: connecting ? (Theme.bgConnecting)
        : demo ? "transparent"   // demo: no background, outline face
        : connected ? (batteryLow ? (Theme.bgLowBattery)
                                  : (altered ? (Theme.bgDisconnected)
                                             : (Theme.bgConnected)))
        : (transportLost || usbMismatch) ? (Theme.bgLowBattery)
        : Theme.bgNeutral   // disconnected / unregistered: neutral (orange is now only 'altered')

    readonly property string stateText: demo ? tr("status_demo")
        : connecting ? tr("status_connecting")
        : connected ? (batteryLow ? tr("status_low_battery") : (altered ? tr("status_custom_firmware") : tr("connected")))
        : usbMismatch ? tr("status_usb_mismatch")
        : transportLost ? tr("status_transport_lost").arg(transport === "usb" ? tr("via_usb") : tr("via_bluetooth"))
        : standby ? tr("not_connected")
        : hasSaved ? tr("status_unavailable")
        : tr("status_no_zowi")

    // ---- Responsive chip visibility ----
    // The whole group (face, name + state, chips) is centred in the bar. Chips
    // are kept by priority while the group fits: Reconnect, battery, MAC,
    // transport, firmware. Narrowing the window drops them from the right
    // (firmware first) until only the face, the name and the state are left.
    // Chip widths do not depend on visibility, so there are no binding loops.
    readonly property real sideMargin: Math.round(12 * k)
    readonly property real chipsGap: Math.round(14 * k)
    readonly property real faceSize: Math.round(32 * k)
    readonly property real textGap: Math.round(10 * k)
    readonly property real textNaturalWidth: Math.max(nameText.implicitWidth, stateLabel.implicitWidth)
    // Name + state never get wider than what is left next to the face.
    readonly property real textWidth: Math.min(textNaturalWidth, width - 2 * sideMargin - faceSize - textGap)
    readonly property real availableForChips:
        width - 2 * sideMargin - faceSize - textGap - textNaturalWidth - chipsGap
    readonly property real groupWidth: faceSize + textGap + textWidth
        + (chipsRow.width > 0 ? chipsGap + chipsRow.width : 0)
    readonly property real groupX: Math.max(sideMargin, (width - groupWidth) / 2)
    // Strict cut-off: once a chip does not fit, every lower-priority one is
    // hidden too (no lonely chip left after a bigger one disappears).
    readonly property bool showReset: resetChip.wanted
        && resetChip.width <= availableForChips
    readonly property real usedAfterLink: 0
    readonly property bool cutAfterReset: resetChip.wanted && !showReset
    readonly property real usedAfterReset: usedAfterLink + (showReset ? resetChip.width + 6 : 0)
    readonly property bool showKeys: keysChip.wanted && !cutAfterReset
        && usedAfterReset + keysChip.width <= availableForChips
    readonly property bool cutAfterKeys: cutAfterReset || (keysChip.wanted && !showKeys)
    readonly property real usedAfterKeys: usedAfterReset + (showKeys ? keysChip.width + 6 : 0)
    readonly property bool showPad: padChip.wanted && !cutAfterKeys
        && usedAfterKeys + padChip.width <= availableForChips
    readonly property bool cutAfterPad: cutAfterKeys || (padChip.wanted && !showPad)
    readonly property real usedAfterPad: usedAfterKeys + (showPad ? padChip.width + 6 : 0)
    readonly property bool showAuto: autoChip.wanted && !cutAfterPad
        && usedAfterPad + autoChip.width <= availableForChips
    readonly property bool cutAfterAuto: cutAfterPad || (autoChip.wanted && !showAuto)
    readonly property real usedAfterAuto: usedAfterPad + (showAuto ? autoChip.width + 6 : 0)
    readonly property bool showBattery: batteryChip.wanted && !cutAfterAuto
        && usedAfterAuto + batteryChip.width <= availableForChips
    readonly property bool cutAfterBattery: cutAfterAuto || (batteryChip.wanted && !showBattery)
    readonly property real usedAfterBattery: usedAfterAuto + (showBattery ? batteryChip.width + 6 : 0)
    readonly property bool showMac: macChip.wanted && !cutAfterBattery
        && usedAfterBattery + macChip.width <= availableForChips
    readonly property bool cutAfterMac: cutAfterBattery || (macChip.wanted && !showMac)
    readonly property real usedAfterMac: usedAfterBattery + (showMac ? macChip.width + 6 : 0)
    readonly property bool showTransport: transportChip.wanted && !cutAfterMac
        && usedAfterMac + transportChip.width <= availableForChips
    readonly property bool cutAfterTransport: cutAfterMac || (transportChip.wanted && !showTransport)
    readonly property real usedAfterTransport: usedAfterMac + (showTransport ? transportChip.width + 6 : 0)
    readonly property bool showFirmware: fwChip.wanted && !cutAfterTransport
        && usedAfterTransport + fwChip.width <= availableForChips
    readonly property bool cutAfterFirmware: cutAfterTransport || (fwChip.wanted && !showFirmware)
    readonly property real usedAfterFirmware: usedAfterTransport + (showFirmware ? fwChip.width + 6 : 0)
    // Current ranking player and score: after the robot chips, shown whether or
    // not a Zowi is connected.
    readonly property bool showPlayer: playerChip.wanted && !cutAfterFirmware
        && usedAfterFirmware + playerChip.width <= availableForChips
    readonly property bool cutAfterPlayer: cutAfterFirmware || (playerChip.wanted && !showPlayer)
    readonly property real usedAfterPlayer: usedAfterFirmware + (showPlayer ? playerChip.width + 6 : 0)
    // Configuration indicators: lowest priority, and shown whether or not a Zowi
    // is connected.
    readonly property bool showSystemCfg: sysCfgChip.wanted && !cutAfterPlayer
        && usedAfterPlayer + sysCfgChip.width <= availableForChips
    readonly property bool cutAfterSystemCfg: cutAfterPlayer || (sysCfgChip.wanted && !showSystemCfg)
    readonly property real usedAfterSystemCfg: usedAfterPlayer + (showSystemCfg ? sysCfgChip.width + 6 : 0)
    readonly property bool showUserCfg: userCfgChip.wanted && !cutAfterSystemCfg
        && usedAfterSystemCfg + userCfgChip.width <= availableForChips

    // Click anywhere on the bar -> detail panel (declared first so the
    // face button, on top, keeps its own clicks).
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: details.opened ? details.close() : details.open()
    }

    // ---- Face + ring ----
    Item {
        id: faceBox
        x: root.groupX
        anchors.verticalCenter: parent.verticalCenter
        width: root.faceSize
        height: root.faceSize
        scale: faceArea.pressed ? 0.85 : 1.0
        Behavior on scale { NumberAnimation { duration: 80 } }
        readonly property bool clickable: root.connected ? root.canDisconnect : root.canReconnect

        Image {
            visible: !root.demo
            anchors.fill: parent
            // Demo draws its own outline face (no PNG shipped): load nothing.
            // `face` can still read "demo" for an instant when `demo` flips back
            // to false (bindings update one after the other), so guard on it too.
            source: (root.demo || root.face === "demo") ? "" : "qrc:/images/android/zowi_" + root.face + "_icon.png"
            sourceSize.width: 96
            sourceSize.height: 96
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
        }

        // Demo: the original face drawn as an outline (no fill, green lines).
        // Coordinates are those of the 224 px original icon.
        Canvas {
            id: demoFace
            visible: root.demo
            anchors.fill: parent
            property color stroke: root.cOk
            onStrokeChanged: requestPaint()
            onWidthChanged: requestPaint()
            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                var k = width / 224
                ctx.scale(k, k)
                ctx.strokeStyle = stroke
                ctx.fillStyle = stroke
                ctx.lineCap = "round"
                ctx.lineJoin = "round"
                // outer circle
                ctx.lineWidth = 2.2 / k
                ctx.beginPath(); ctx.arc(112, 112, 112 - 1.1 / k, 0, 2 * Math.PI); ctx.stroke()
                // head + lower flap
                ctx.lineWidth = 1.7 / k
                function rrect(x, y, w, h, r) {
                    ctx.beginPath()
                    ctx.moveTo(x + r, y); ctx.lineTo(x + w - r, y)
                    ctx.quadraticCurveTo(x + w, y, x + w, y + r)
                    ctx.lineTo(x + w, y + h - r)
                    ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h)
                    ctx.lineTo(x + r, y + h)
                    ctx.quadraticCurveTo(x, y + h, x, y + h - r)
                    ctx.lineTo(x, y + r)
                    ctx.quadraticCurveTo(x, y, x + r, y)
                    ctx.closePath(); ctx.stroke()
                }
                rrect(60, 68, 103, 67, 8)
                rrect(60, 140, 103, 19, 6)
                // eyes
                ctx.beginPath(); ctx.arc(92, 111, 8, 0, 2 * Math.PI); ctx.fill()
                ctx.beginPath(); ctx.arc(132, 111, 8, 0, 2 * Math.PI); ctx.fill()
                // smile
                ctx.beginPath(); ctx.moveTo(101, 145); ctx.lineTo(112, 153); ctx.lineTo(123, 145); ctx.stroke()
            }
        }

        // The face is the connect / reconnect / disconnect button: it presses in when
        // clicked. When there is nothing to do (connecting, demo, transport lost, no
        // saved Zowi) it is disabled and the click opens the detail panel.
        Rectangle {
            id: ring
            visible: root.connecting || root.transportLost
            anchors.centerIn: parent
            width: Math.round(root.faceSize * 1.25)
            height: width
            radius: width / 2
            color: "transparent"
            border.width: 2
            border.color: root.connecting ? root.cBlue : root.cError

            SequentialAnimation on opacity {
                running: root.connecting
                loops: Animation.Infinite
                NumberAnimation { to: 0.25; duration: 650; easing.type: Easing.InOutQuad }
                NumberAnimation { to: 1.0; duration: 650; easing.type: Easing.InOutQuad }
                onRunningChanged: if (!running) ring.opacity = 1.0
            }
        }

        MouseArea {
            id: faceArea
            anchors.fill: parent
            anchors.margins: -4
            enabled: faceBox.clickable
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.connected ? root.disconnectClicked() : root.reconnectClicked()
            ToolTip.visible: containsMouse
            ToolTip.delay: 300
            ToolTip.text: root.connected ? root.tr("face_click_disconnect")
                        : root.tr(root.standby ? "face_click_connect" : "face_click_reconnect")
        }
    }

    // ---- Name + state ----
    Column {
        anchors.verticalCenter: parent.verticalCenter
        x: faceBox.x + faceBox.width + root.textGap
        width: root.textWidth
        spacing: 1

        Text {
            id: nameText
            width: parent.width
            text: root.name !== "" ? root.name : "Zowi"
            font.pixelSize: Math.round(15 * root.k)
            font.bold: true
            color: root.textColor
            elide: Text.ElideRight
        }
        Text {
            id: stateLabel
            width: parent.width
            text: root.stateText
            font.pixelSize: Math.round(12 * root.k)
            color: root.textColor
            opacity: 0.85
            elide: Text.ElideRight
        }
    }

    // ---- Chips ----
    Row {
        id: chipsRow
        anchors.verticalCenter: parent.verticalCenter
        x: root.groupX + root.faceSize + root.textGap + root.textWidth + root.chipsGap
        spacing: Math.round(6 * root.k)

        // Battery: icon drawn in code (there is no original battery bitmap).
        // Factory reset: shown after "Reset Zowi" until the robot is switched on again.
        Rectangle {
            id: resetChip
            readonly property bool wanted: root.factoryReset
            visible: root.showReset
            height: Math.round(24 * root.k)
            width: height
            radius: height / 2
            color: Theme.surface
            border.width: 1
            border.color: root.cBlue

            Text {
                anchors.centerIn: parent
                text: "\uD83E\uDD16"   // robot face
                font.pixelSize: Math.round(13 * root.k)
            }
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.NoButton
                ToolTip.visible: containsMouse
                ToolTip.delay: 300
                ToolTip.text: root.tr("factory_reset_tooltip")
            }
        }

        // Keyboard control from any screen is on (Settings option).
        Rectangle {
            id: keysChip
            readonly property bool wanted: root.keyboardControl
            visible: root.showKeys
            height: Math.round(24 * root.k)
            width: height
            radius: height / 2
            color: Theme.surface
            border.width: 1
            border.color: root.cBlue

            Text {
                anchors.centerIn: parent
                text: "\u2328\uFE0F"   // keyboard
                font.pixelSize: Math.round(13 * root.k)
            }
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.NoButton
                ToolTip.visible: containsMouse
                ToolTip.delay: 300
                ToolTip.text: root.tr("keyboard_control_tooltip")
            }
        }

        // A game controller is plugged in (always works on the Gamepad screen; from
        // any screen too when its Settings option is on, which the tooltip says).
        Rectangle {
            id: padChip
            readonly property bool wanted: root.gamepadConnected
            visible: root.showPad
            height: Math.round(24 * root.k)
            width: height
            radius: height / 2
            color: Theme.surface
            border.width: 1
            border.color: root.cBlue

            Text {
                anchors.centerIn: parent
                text: "\uD83C\uDFAE"   // video game controller
                font.pixelSize: Math.round(13 * root.k)
            }
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.NoButton
                ToolTip.visible: containsMouse
                ToolTip.delay: 300
                ToolTip.text: root.tr(root.gamepadGlobal ? "gamepad_tooltip_global" : "gamepad_tooltip")
                              + (root.gamepadName !== "" ? "\n" + root.gamepadName : "")
            }
        }

        // "Connect at start-up" is on (Settings option).
        Rectangle {
            id: autoChip
            readonly property bool wanted: root.startupConnect
            visible: root.showAuto
            height: Math.round(24 * root.k)
            width: height
            radius: height / 2
            color: Theme.surface
            border.width: 1
            border.color: root.cBlue

            Text {
                anchors.centerIn: parent
                text: "\uD83D\uDD0C"   // electric plug
                font.pixelSize: Math.round(13 * root.k)
            }
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.NoButton
                ToolTip.visible: containsMouse
                ToolTip.delay: 300
                ToolTip.text: root.tr("startup_connect_tooltip")
            }
        }

        Rectangle {
            id: batteryChip
            readonly property bool wanted: root.connected && root.battery >= 0
            readonly property color c: root.batteryLow ? root.cError : root.cOk
            visible: root.showBattery
            height: Math.round(24 * root.k)
            radius: height / 2
            width: batRow.implicitWidth + Math.round(18 * root.k)
            color: c          // red when low, green otherwise

            Row {
                id: batRow
                anchors.centerIn: parent
                spacing: Math.round(5 * root.k)

                Item {
                    width: Math.round(24 * root.k)
                    height: Math.round(12 * root.k)
                    anchors.verticalCenter: parent.verticalCenter

                  // The icon is drawn for 24x12 and scaled with the bar.
                  Item {
                    width: 24
                    height: 12
                    scale: root.k
                    transformOrigin: Item.TopLeft

                    Rectangle {
                        width: 21
                        height: 12
                        radius: 2
                        color: "transparent"
                        border.width: 1.5
                        border.color: Theme.surface

                        Rectangle {
                            x: 2.5
                            y: 2.5
                            height: 7
                            width: Math.max(1, 15 * Math.max(0, Math.min(100, root.battery)) / 100)
                            radius: 1
                            color: Theme.surface
                        }
                    }
                    Rectangle {
                        x: 21
                        y: 3.5
                        width: 2
                        height: 5
                        radius: 1
                        color: Theme.surface
                    }
                  }
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.battery + "%"
                    font.pixelSize: Math.round(12 * root.k)
                    font.bold: true
                    color: Theme.textInverse
                }
            }

            // While the battery is low, say when it got low (kept for the session).
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.NoButton
                ToolTip.visible: containsMouse && root.batteryLow
                ToolTip.delay: 300
                ToolTip.text: root.lowBatteryTime !== "" ? root.tr("battery_low_at").arg(root.lowBatteryTime)
                                                         : root.tr("battery_low_tip")
            }
        }

        Rectangle {
            id: transportChip
            readonly property bool wanted: root.connected
            visible: root.showTransport
            height: Math.round(24 * root.k)
            radius: height / 2
            width: trText.implicitWidth + Math.round(18 * root.k)
            // BT: yellow text on blue. USB: brown text on yellow.
            readonly property color yellow: Theme.warningText
            color: root.transport === "usb" ? yellow : root.cBlue
            border.width: 0

            Text {
                id: trText
                anchors.centerIn: parent
                text: root.transport === "usb" ? "USB" : "BT"
                font.pixelSize: Math.round(11 * root.k)
                font.bold: true
                color: root.transport === "usb" ? Theme.textOnWarning : transportChip.yellow
            }
        }

        Rectangle {
            id: fwChip
            readonly property bool wanted: root.connected && root.appId !== ""
            // Highlighted when it is not the base firmware.
            readonly property color c: root.altered ? root.cWarn : (Theme.firmware)
            visible: root.showFirmware
            height: Math.round(24 * root.k)
            radius: height / 2
            width: fwText.implicitWidth + Math.round(18 * root.k)
            color: root.altered ? Theme.bgDisconnected : Theme.surface
            border.width: root.altered ? 2 : 1
            border.color: c

            Text {
                id: fwText
                anchors.centerIn: parent
                text: root.appId
                font.pixelSize: Math.round(11 * root.k)
                font.bold: true
                color: Qt.darker(fwChip.c, 1.2)
            }
        }

        // MAC: always visible while known (decision 2 in the HOWTO).
        Rectangle {
            id: macChip
            readonly property bool wanted: root.mac !== "" && !root.demo
            visible: root.showMac
            height: Math.round(24 * root.k)
            radius: height / 2
            width: macText.implicitWidth + Math.round(18 * root.k)
            color: Theme.surface
            border.width: 1
            border.color: root.cBlue

            Text {
                id: macText
                anchors.centerIn: parent
                text: root.mac
                font.pixelSize: Math.round(11 * root.k)
                font.bold: true
                color: root.cBlue
            }

            // Ten quick clicks (each within 1.5 s of the previous one) open the
            // administration shortcuts (TN22). At the seventh click a small hint says
            // that three are left. The clicks propagate, so the bar's detail panel still opens.
            property int quickClicks: 0
            Timer {
                id: quickClickWindow
                interval: 1500
                onTriggered: macChip.quickClicks = 0
            }
            ToolTip {
                id: quickClickHint
                parent: macChip
                timeout: 1500
                background: Rectangle {
                    color: Theme.surface
                    border.color: Theme.accent
                    border.width: 2
                    radius: 8
                }
                contentItem: Text {
                    text: quickClickHint.text
                    color: Theme.primary
                    font.pixelSize: 13
                    font.bold: true
                }
            }
            MouseArea {
                anchors.fill: parent
                propagateComposedEvents: true
                onClicked: {
                    macChip.quickClicks++
                    quickClickWindow.restart()
                    if (!root.adminAllowed) {
                        // Shortcuts off: the click still opens the detail panel, as on the
                        // rest of the bar, and the seventh one says why nothing else happens.
                        details.opened ? details.close() : details.open()
                        if (macChip.quickClicks >= 7) {
                            macChip.quickClicks = 0
                            quickClickWindow.stop()
                            quickClickHint.timeout = 3500
                            quickClickHint.text = root.tr(root.adminLockOrigin("shortcuts") === "system"
                                                          ? "admin_shortcuts_off_system"
                                                          : "admin_shortcuts_off_default")
                            quickClickHint.open()
                        }
                        return
                    }
                    if (macChip.quickClicks >= 10) {
                        macChip.quickClicks = 0
                        quickClickWindow.stop()
                        quickClickHint.close()
                        root.adminShortcutsRequested()
                    } else if (macChip.quickClicks === 7) {
                        // Only one hint, when three clicks are left.
                        quickClickHint.timeout = 1500
                        quickClickHint.text = root.tr("admin_hint").arg(3)
                        quickClickHint.open()
                    }
                }
            }
        }

        // Current ranking player and total score: teal-green chip, the player in white
        // and the score bigger, in a bright orange.
        Rectangle {
            id: playerChip
            readonly property bool wanted: root.playerName !== ""
            visible: root.showPlayer
            height: Math.round(24 * root.k)
            radius: height / 2
            width: playerRow.implicitWidth + Math.round(20 * root.k)
            color: Theme.chipPlayer   // teal green: apart from the battery chip, white and orange read well on it
            border.width: 0

            MouseArea {
                anchors.fill: parent
                enabled: root.playerClickable
                cursorShape: root.playerClickable ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: root.playerClicked()
            }
            HoverTip { text: root.playerClickable ? root.tr("tip_player") : "" }

            Row {
                id: playerRow
                anchors.centerIn: parent
                spacing: Math.round(6 * root.k)

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.playerName
                    font.pixelSize: Math.round(11 * root.k)
                    font.bold: true
                    color: Theme.textInverse
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.playerScore
                    font.pixelSize: Math.round(15 * root.k)
                    font.bold: true
                    color: Theme.chipScore
                }
            }
        }

        // Configuration layers: a small emoticon per optional file found. Hover for
        // a short explanation (no paths: technical). The user one is dimmed when the system does not allow it.
        // Ctrl+Alt+click lists the keys of that file (configKeysRequested).
        Rectangle {
            id: sysCfgChip
            readonly property bool wanted: root.systemConfig
            visible: root.showSystemCfg
            height: Math.round(24 * root.k)
            width: height
            radius: height / 2
            color: Theme.surface
            border.width: 1
            border.color: root.cBlue

            Text {
                anchors.centerIn: parent
                text: "\uD83D\uDDA5\uFE0F"   // desktop computer
                font.pixelSize: Math.round(13 * root.k)
            }
            MouseArea {
                id: sysCfgHover
                anchors.fill: parent
                hoverEnabled: true
                // Only Ctrl+Alt+click is taken here; a plain click goes on to the bar
                // (detail panel), as before.
                acceptedButtons: Qt.LeftButton
                onPressed: function(mouse) { mouse.accepted = root.isCtrlAlt(mouse) }
                onClicked: function(mouse) { if (root.isCtrlAlt(mouse)) root.configKeysRequested("system") }
                ToolTip.visible: containsMouse
                ToolTip.delay: 300
                ToolTip.text: root.tr("config_system_tooltip")
            }
        }

        Rectangle {
            id: userCfgChip
            readonly property bool wanted: root.userConfig
            visible: root.showUserCfg
            height: Math.round(24 * root.k)
            width: height
            radius: height / 2
            color: Theme.surface
            border.width: 1
            border.color: root.cBlue
            opacity: root.userConfigIgnored ? 0.45 : 1.0

            Text {
                anchors.centerIn: parent
                text: "\uD83D\uDC64"   // bust in silhouette
                font.pixelSize: Math.round(13 * root.k)
            }
            MouseArea {
                id: userCfgHover
                anchors.fill: parent
                hoverEnabled: true
                // Only Ctrl+Alt+click is taken here; a plain click goes on to the bar
                // (detail panel), as before.
                acceptedButtons: Qt.LeftButton
                onPressed: function(mouse) { mouse.accepted = root.isCtrlAlt(mouse) }
                onClicked: function(mouse) { if (root.isCtrlAlt(mouse)) root.configKeysRequested("user") }
                ToolTip.visible: containsMouse
                ToolTip.delay: 300
                ToolTip.text: root.userConfigIgnored ? root.tr("config_user_ignored_tooltip")
                                                     : root.tr("config_user_tooltip")
            }
        }
    }

    // ---- Detail panel (in-window popup, no window-type popup: Wayland) ----
    Popup {
        id: details
        parent: root
        // Right under the bar, centred horizontally on it.
        x: Math.round((root.width - width) / 2)
        y: root.height + 2
        width: Math.min(340, root.width - 24)
        padding: 14
        modal: false
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            radius: 10
            color: Theme.surface
            border.width: 1
            border.color: root.fg
        }

        contentItem: Column {
            spacing: 6

            Text {
                text: (root.name !== "" ? root.name : "Zowi") + " — " + root.stateText
                font.pixelSize: 14
                font.bold: true
                color: root.textColor
                width: parent.width
                wrapMode: Text.WordWrap
            }

            Rectangle {
                visible: root.canReconnect
                height: 28
                radius: 14
                width: rc2.implicitWidth + 28
                color: Theme.surface
                border.width: 1.5
                border.color: root.cBlue
                Text {
                    id: rc2
                    anchors.centerIn: parent
                    text: root.tr("status_reconnect")
                    font.pixelSize: 12
                    font.bold: true
                    color: root.cBlue
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: { details.close(); root.reconnectClicked() }
                }
            }

            Repeater {
                model: [
                    [root.tr("detail_mac"), root.mac !== "" ? root.mac : "—"],
                    [root.tr("detail_transport"), root.connected
                        ? (root.transport === "usb" ? root.tr("via_usb") : root.tr("via_bluetooth")) : "—"],
                    [root.tr("detail_firmware"), root.appId !== ""
                        ? (root.altered ? root.tr("detail_firmware_custom") : root.tr("detail_firmware_base")).arg(root.appId)
                        : "—"],
                    [root.tr("detail_battery"), root.connected && root.battery >= 0
                        ? root.tr("detail_battery_value").arg(root.battery).arg(root.lowBatteryThreshold)
                        : "—"]
                ]
                delegate: Row {
                    spacing: 8
                    Text {
                        width: 110
                        text: modelData[0]
                        font.pixelSize: 12
                        color: Theme.textSecondary
                    }
                    Text {
                        width: 190
                        text: modelData[1]
                        font.pixelSize: 12
                        color: Theme.text
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // Administration locks: only when there is one, small and in a quiet colour,
            // so a child does not notice it but a teacher who looks can tell why a
            // shortcut or an option does nothing.
            Item {
                visible: root.adminLocks.length > 0
                width: parent.width
                height: 9
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    height: 1
                    color: Theme.textSecondary
                    opacity: 0.3
                }
            }
            Text {
                visible: root.adminLocks.length > 0
                text: "\uD83D\uDD12 " + root.tr("admin_section")   // lock
                font.pixelSize: 11
                font.bold: true
                color: Theme.textSecondary
            }
            Repeater {
                model: root.adminLocks
                delegate: Text {
                    width: 300
                    text: root.tr("admin_lock_" + modelData.id) + " · "
                          + root.tr(modelData.bySystem ? "admin_by_system" : "admin_by_default")
                    font.pixelSize: 11
                    color: Theme.textSecondary
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
