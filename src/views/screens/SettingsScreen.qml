// SettingsScreen: app configuration hub (mirrors ZowiAppReborn's settings).
// Options: restore firmware (stub), rename (reuses WizardRenameScreen),
// search updates, delete achievements, forget Zowi (like
// SplashScreen reset), calibrate (stub), and Help (external link).
import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

ScreenTemplate {
    
    id: settings
    screenName: "SettingsScreen"

    title: tr("settings")
    showBackButton: true

    signal renameRequested()
    signal forgetCompleted()
    signal calibrationRequested()
    signal languageRequested()      // back to the splash screen to pick another language

    property bool forgetting: false
    property bool restoring: false
    property bool switching: false
    property bool batteryLow: false
    property int restoreProgress: 0
    property string connectionStatus: settings.connectionStatusText()
    property color connectionStatusColor: settings.computeConnectionStatusColor()
    property var updateRequest: null
    property string updateMessage: ""
    property bool updateLinkVisible: false

    function tr(source) { return Translator.translate("SettingsScreen.qml", source) }

    function checkUpdates() {
        updateLinkVisible = false
        updateDialog.open()
        if (!UpdatePlatform.source) {
            updateMessage = tr("update_unsupported")
            updateLinkVisible = true
            return
        }
        updateMessage = tr("update_checking")
        var url = UpdatePlatform.source === "github"
                ? UpdateCheck.githubLatestReleaseUrl()
                : UpdateCheck.packagesIndexUrl(UpdatePlatform.source)
        var request = new XMLHttpRequest()
        updateRequest = request
        request.onreadystatechange = function() {
            if (request.readyState !== XMLHttpRequest.DONE || settings.updateRequest !== request)
                return
            updateTimeout.stop()
            settings.updateRequest = null
            settings.processUpdateResponse(request.status, request.responseText)
        }
        try {
            request.open("GET", url, true)
            request.send()
            updateTimeout.restart()
        } catch (e) {
            updateRequest = null
            updateMessage = tr("update_error")
        }
    }

    function processUpdateResponse(status, body) {
        updateLinkVisible = false
        if (status !== 200) {
            updateMessage = tr("update_error")
            return
        }
        var version = UpdatePlatform.source === "github"
                ? UpdateCheck.releaseVersion(body) : UpdateCheck.packageVersion(body)
        var comparison = UpdateCheck.compareVersions(version, AppVersion)
        if (typeof comparison !== "number") {
            updateMessage = tr("update_error")
        } else if (comparison <= 0) {
            updateMessage = tr("update_current").arg(AppVersion)
        } else {
            var guidance = UpdatePlatform.method === "apt" ? tr("update_apt")
                         : UpdatePlatform.method === "appimage" ? tr("update_appimage")
                         : UpdatePlatform.method === "windows" ? tr("update_windows")
                         : tr("update_manual")
            updateMessage = tr("update_available").arg(version).arg(AppVersion) + "\n\n" + guidance
            updateLinkVisible = true
        }
    }

    function cancelUpdateCheck() {
        updateTimeout.stop()
        var request = updateRequest
        updateRequest = null
        if (request) request.abort()
    }

    Component.onDestruction: cancelUpdateCheck()

    Timer {
        id: updateTimeout
        interval: 15000
        onTriggered: {
            settings.cancelUpdateCheck()
            settings.updateMessage = settings.tr("update_error")
        }
    }

    Dialog {
        id: updateDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        width: Math.min(parent ? parent.width * 0.9 : 440, 440)
        onClosed: settings.cancelUpdateCheck()
        background: Rectangle {
            radius: 20
            color: Theme.surface
            border.color: Theme.accent
            border.width: 2
        }
        contentItem: Column {
            spacing: 14
            Text {
                width: parent.width
                text: settings.tr("update")
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: 20
                font.bold: true
                color: Theme.primary
            }
            Flickable {
                width: parent.width
                height: Math.min(updateText.implicitHeight, Math.max(50, (updateDialog.parent ? updateDialog.parent.height : settings.height) - 230))
                contentHeight: updateText.implicitHeight
                clip: true
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                Text {
                    id: updateText
                    width: parent.width
                    text: settings.updateMessage
                    textFormat: Text.PlainText
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    font.pixelSize: 14
                    color: Theme.primary
                }
            }
            HandButton {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: settings.updateLinkVisible
                width: Math.min(parent.width, 240)
                height: 44
                text: Config.btn("⬇️", settings.tr("update_downloads"))
                onClicked: Qt.openUrlExternally("https://github.com/eduardomillan/ZowiDesktop/releases/latest")
                contentItem: Text {
                    text: parent.text
                    color: Theme.textInverse
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: height / 2
                    color: Theme.accent
                }
            }
            HandButton {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(parent.width, 240)
                height: 44
                text: Config.btn("✖️", settings.tr("update_close"))
                onClicked: updateDialog.close()
                contentItem: Text {
                    text: parent.text
                    color: Theme.primary
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: height / 2
                    color: "transparent"
                    border.color: Theme.accent
                    border.width: 2
                }
            }
        }
    }

    function transportLabel(t) {
        if (t === Robot.TransportUsb) return tr("via_usb")
        if (t === Robot.TransportBluetooth) return tr("via_bluetooth")
        return tr("via_bluetooth")
    }

    function registeredTransportLabel() {
        var r = Session.loadActiveZowiTransport()
        if (r === "usb") return tr("via_usb")
        if (r === "bluetooth" || r === "bt") return tr("via_bluetooth")
        return transportLabel(Robot.activeTransport)
    }

    // --- Connection situation helpers -------------------------------------
    function withName(base) {
        var n = Session.loadActiveZowiName() || ""
        return n !== "" ? base + " " + n : base
    }

    function connectionStatusText() {
        var s = Robot.situation
        if (s === Robot.SituationConnected)
            return withName(tr("status_connected").arg(transportLabel(Robot.activeTransport)))
        if (s === Robot.SituationConnecting)
            return tr("status_connecting")
        if (s === Robot.SituationDisconnected)
            return withName(tr("status_disconnected"))
        if (s === Robot.SituationStandby)
            return withName(tr("status_standby"))
        if (s === Robot.SituationTransportLost)
            return withName(tr("status_transport_lost").arg(registeredTransportLabel()))
        if (s === Robot.SituationUnregistered)
            return tr("status_unregistered")
        return withName(tr("status_demo"))
    }

    function computeConnectionStatusColor() {
        var s = Robot.situation
        if (s === Robot.SituationConnected)
            return Theme.primary
        if (s === Robot.SituationConnecting)
            return Theme.primary
        if (s === Robot.SituationDemo || s === Robot.SituationTransportLost)
            return Theme.error
        return Theme.firmware
    }

    // Returns the list of contextual actions for the current situation. Each
    // entry is { label: <i18n key>, action: <fn> }.
    function connectionActions() {
        var s = Robot.situation
        var acts = []
        if (s === Robot.SituationStandby) {
            acts.push({ label: "action_connect", action: settings.connectRegistered })
            acts.push({ label: "action_forget_reconfigure", action: settings.forgetZowi })
        } else if (s === Robot.SituationDisconnected) {
            acts.push({ label: "action_retry", action: settings.retryConnection })
            acts.push({ label: "action_forget_reconfigure", action: settings.forgetZowi })
        } else if (s === Robot.SituationTransportLost) {
            acts.push({ label: "action_retry", action: settings.retryConnection })
            acts.push({ label: "action_forget_reconfigure", action: settings.forgetZowi })
        } else if (s === Robot.SituationUnregistered) {
            acts.push({ label: "action_register", action: settings.startRegistration })
        } else if (s === Robot.SituationDemo) {
            acts.push({ label: "action_refresh", action: settings.refreshTransports })
        }
        // USB quick-connect whenever USB is present but we are not connected.
        if (Robot.usbAvailable && !Robot.connected &&
            s !== Robot.SituationUnregistered) {
            acts.push({ label: "action_connect_usb", action: settings.connectUsb })
        }
        return acts
    }

    function retryConnection() {
        if (msgBar.visible || settings.restoring || settings.switching) return
        settings.switching = true
        var ok = false

        // Disconnected: retry with registered transport (don't change preference)
        if (Robot.situation === Robot.SituationDisconnected) {
            var regTransport = Session.loadActiveZowiTransport()
            if (regTransport === "usb") {
                Robot.connectUsb()
                ok = Robot.connected
            } else if (regTransport === "bt" || regTransport === "bluetooth") {
                var addr = Session.loadActiveZowiDeviceAddress()
                if (addr) {
                    Robot.connectToDevice(addr)
                    ok = Robot.connected
                }
            }
            settings.switching = false
            if (ok) msgBar.show(tr("transport_switched"))
            else msgBar.show(tr("transport_failed"), Theme.error)
        }
        // TransportLost: refresh availability; auto-reconnect handles re-plug
        else if (Robot.situation === Robot.SituationTransportLost) {
            settings.switching = false
            Robot.refreshTransports()
        }
    }

    // Standby (manual start-up): connect to the registered Zowi over its transport.
    function connectRegistered() {
        if (msgBar.visible || settings.restoring) return
        if (Session.loadActiveZowiTransport() === "usb") Robot.connectUsb()
        else Robot.connectToDevice(Session.loadActiveZowiDeviceAddress())
    }

    function connectUsb() {
        if (msgBar.visible || settings.restoring) return
        Robot.connectUsb()
    }

    function refreshTransports() {
        Robot.refreshTransports()
    }

    function startRegistration() {
        if (msgBar.visible || settings.restoring) return
        Session.saveWizardDismissed(false)
        Robot.setTransportPreference(Robot.TransportAuto)
        settings.forgetCompleted()
    }

    // `connGated: true` options are only usable while a Zowi is connected
    // (mirrors ZowiAppReborn's zowiDependantViews: rename, restore firmware,
    // calibrate). The rest are always available.
    // Restore is also disabled if the robot already has the base firmware.
    function isBaseFirmware() {
        return Robot.appId === "ZOWI_BASE_v2"
    }

    // Keyboard control of the robot from any screen (see GlobalKeyControl); main.qml owns the state.
    property bool keyboardGlobal: false
    signal keyboardGlobalChanged2(bool on)
    // Game controller from any screen: same idea, its own option. Only listed when the
    // app can read a controller (Gamepad.supported, set by main.qml).
    property bool gamepadSupported: false
    property bool gamepadGlobal: false
    signal gamepadGlobalChanged2(bool on)

    property var options: allOptions.filter(function(o) {
        return o.key !== "gamepad_global" || settings.gamepadSupported
    })
    property var allOptions: [
        { key: "restore",        desc: "restore_desc",        connGated: true,  action: function() { settings.restoreFirmware() }, enabledWhen: function() { return !settings.isBaseFirmware() } },
        { key: "rename",         desc: "rename_desc",         connGated: true,  action: function() { settings.renameRequested() } },
        { key: "calibrate",      desc: "calibrate_desc",      connGated: true,  enabledWhen: function() { return settings.isBaseFirmware() }, action: function() { settings.calibrationRequested() } },
        { key: "update",         desc: "update_desc",         connGated: false, action: function() { settings.checkUpdates() } },
        { key: "language",       desc: "language_desc",       connGated: false, action: function() { settings.languageRequested() } },
        { key: "startup_connect", desc: "startup_connect_desc", connGated: false,
          toggle: function() { return Robot.startupConnect },
          lockedWhen: function() { return Robot.startupConnectLocked }, lockedDesc: "startup_connect_locked",
          action: function() { Robot.startupConnect = !Robot.startupConnect } },
        { key: "keyboard_global", desc: "keyboard_global_desc", connGated: false,
          toggle: function() { return settings.keyboardGlobal },
          action: function() { settings.keyboardGlobal = !settings.keyboardGlobal; settings.keyboardGlobalChanged2(settings.keyboardGlobal) } },
        { key: "gamepad_global", desc: "gamepad_global_desc", connGated: false,
          toggle: function() { return settings.gamepadGlobal },
          action: function() { settings.gamepadGlobal = !settings.gamepadGlobal; settings.gamepadGlobalChanged2(settings.gamepadGlobal) } },
        { key: "theme",          desc: "theme_desc",          connGated: false, action: function() { themeDialog.open() } },
        { key: "achievements",   desc: "achievements_desc",   connGated: false, action: function() { deleteAchievementsDialog.open() } },
        { key: "forget",         desc: "forget_desc",         connGated: false, needsRegistration: true, action: function() { settings.forgetZowi() } },
        { key: "reset",          desc: "reset_desc",          connGated: true,  enabledWhen: function() { return Robot.deviceName !== "$" }, action: function() { settings.resetZowi() } },
        { key: "help",           desc: "help_desc",           connGated: false, action: function() { settings.openHelp() } },
        { key: "quit",           desc: "quit_desc",           connGated: false, action: function() { quitConfirm.active = true } }
    ].filter(function(o) { return o.key !== "achievements" || Achievements.enabled })

    function restoreFirmware() {
        if (msgBar.visible) return
        if (settings.restoring) return
        if (!Robot.connected) {
            msgBar.show(tr("restore_failed"), Theme.error)
            return
        }
        if (settings.isBaseFirmware()) {
            msgBar.show(tr("restore_already_base"))
            return
        }
        // One confirmation for everything: it says what will happen and, when the
        // battery is already known to be low, warns about it in the same dialog.
        restoreConfirm.lowBattery = Robot.batteryLow
        restoreConfirm.active = true
    }

    // The user confirmed: run the restore.
    function startRestore(batteryAcknowledged) {
        if (settings.restoring || !Robot.connected) return
        settings.restoring = true
        restoreProgress = 0
        msgBar.show(tr("restore_started"))
        // Phase 2: restoreFirmware() reports progress and outcome via dedicated
        // signals (onFirmwareRestoreStarted / Progress / Finished). When the
        // dialog already warned about a low battery, the restore does not ask again.
        Robot.restoreFirmware(Config.get("factory_firmware_path"), batteryAcknowledged)
    }

    // Help opens the user guide in the language the app shows now, like
    // Welcome's "Learn more": help_url + "/" + the locale's two letters
    // (es, ca, va, en, fr, bg, de, it, pt, ru: one folder each on the website).
    function openHelp() {
        var base = String(Config.get("help_url")).replace(/\/+$/, "")
        var lang = Translator.currentLocale().substring(0, 2)
        Qt.openUrlExternally(base + "/" + lang + "/")
    }

    // Asks first: forgetting clears the registration (and may rename the robot).
    function forgetZowi() {
        if (msgBar.visible || settings.forgetting) return
        forgetConfirm.active = true
    }

    // Reset to factory state ("$"): asks first; enabled only with a connected robot
    // that is not already in factory state.
    property bool resetting: false
    function resetZowi() {
        if (msgBar.visible || settings.resetting || !Robot.connected || Robot.deviceName === "$") return
        resetConfirm.active = true
    }
    function doResetZowi() {
        if (!Robot.connected) return
        settings.resetting = true
        resetTimer.restart()
        Robot.sendData("R $\r")
    }
    function resetFinished(ok) {
        if (!settings.resetting) return
        settings.resetting = false
        resetTimer.stop()
        if (ok) {
            // The robot now has the factory name "$": drop the link and connect
            // again a moment later over the registered transport.
            resetInfo.active = true
            Session.saveString("activeZowiReset", "1")   // status bar shows the factory chip
            settings._resetAddress = Session.loadActiveZowiDeviceAddress()
            settings._resetTransport = Session.loadActiveZowiTransport()
            Robot.userDisconnect()
            reconnectTimer.restart()
        } else {
            msgBar.show(tr("reset_failed"), Theme.error)
        }
    }
    property string _resetAddress: ""
    property string _resetTransport: ""
    // Last step of the reset: once the app is connected again, disconnect it
    // for good (the user reconnects when they want). Gives up after 15 s.
    property bool _resetFinalDisconnect: false
    Timer {
        id: finalDisconnectTimer
        interval: 1500
        onTriggered: Robot.userDisconnect()
    }
    Timer {
        id: finalDisconnectGiveUp
        interval: 15000
        onTriggered: settings._resetFinalDisconnect = false
    }
    Connections {
        target: Robot
        function onConnectedChanged() {
            if (Robot.connected && settings._resetFinalDisconnect) {
                settings._resetFinalDisconnect = false
                finalDisconnectGiveUp.stop()
                finalDisconnectTimer.restart()
            }
        }
    }
    Timer {
        id: reconnectTimer
        interval: 1500
        onTriggered: {
            if (Robot.connected || Robot.connecting) return
            settings._resetFinalDisconnect = true
            finalDisconnectGiveUp.restart()
            if (settings._resetTransport === "usb") Robot.connectUsb()
            else if (settings._resetAddress !== "") Robot.connectToDevice(settings._resetAddress)
        }
    }
    Timer {
        id: resetTimer
        interval: 3000
        // Over USB the robot often sends no ack: do not report a failure there.
        onTriggered: settings.resetFinished(Robot.connected && Robot.activeTransport === Robot.TransportUsb)
    }
    Connections {
        target: Robot
        function onFinalAckReceived() { settings.resetFinished(true) }
    }
    // Information after the reset: what happens next (one button).
    ConfirmOverlay {
        id: resetInfo
        parent: settings
        anchors.fill: parent
        titleText: tr("reset_info")
        confirmText: tr("reset_info_ok")
        cancelText: ""
    }
    ConfirmOverlay {
        id: resetConfirm
        parent: settings
        anchors.fill: parent
        titleText: tr("reset_confirm")
        confirmText: tr("confirm")
        cancelText: tr("cancel")
        onConfirmed: settings.doResetZowi()
    }

    function doForgetZowi() {
        settings.forgetting = true
        // Forget the Zowi registered in the session. The controller renames
        // it first only if it is the robot connected right now (TB21).
        forgetter.forget()
    }

    ConfirmOverlay {
        id: forgetConfirm
        parent: settings
        anchors.fill: parent
        titleText: tr("forget_confirm")
        confirmText: tr("confirm")
        cancelText: tr("cancel")
        onConfirmed: settings.doForgetZowi()
    }

    ForgetController {
        id: forgetter
        onForgetFinished: function(unpaired, message) {
            settings.forgetting = false
            if (forgetter.resultIsError)
                msgBar.show(forgetter.resultText, Theme.error)
            else
                msgBar.show(forgetter.resultText)
            settings.forgetCompleted()
        }
        onStatusMessage: function(text) { msgBar.show(text) }
    }

    Connections {
        target: Robot
        // Phase 2: restore progress/outcome arrive through dedicated signals
        // instead of being multiplexed onto errorOccurred.
        function onFirmwareRestoreStarted() {
            if (!settings.restoring) return
            restoreProgress = 0
        }
        function onFirmwareRestoreProgress(percent, written, total) {
            if (!settings.restoring) return
            restoreProgress = percent
        }
        function onFirmwareRestoreFinished(success, message) {
            if (!settings.restoring) return
            settings.restoring = false
            settings.batteryLow = false
            restoreProgress = success ? 100 : 0
            if (success)
                msgBar.show(tr("restore_success"))
            else
                msgBar.show(tr("restore_failed"), Theme.error)
        }
        // Phase 3: the restore completed the upload but the reported battery is
        // below the safe threshold; ask the user to confirm before finishing.
        function onFirmwareRestoreBatteryLow(level) {
            if (!settings.restoring) return
            settings.batteryLow = true
        }
        function onSituationChanged() {
            settings.connectionStatus = settings.connectionStatusText()
            settings.connectionStatusColor = settings.computeConnectionStatusColor()
        }
        function onConnectingChanged() {
            settings.connectionStatus = settings.connectionStatusText()
            settings.connectionStatusColor = settings.computeConnectionStatusColor()
        }
    }

    Connections {
        target: Session
        function onSessionChanged() {
            settings.connectionStatus = settings.connectionStatusText()
            settings.connectionStatusColor = settings.computeConnectionStatusColor()
        }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: optionCol.height
        clip: true

        Column {
            id: optionCol
            width: parent.width

            // --- Connection status + contextual actions ---
            // The transport is no longer chosen manually: the controller's
            // situation state machine (see docs/project/TRANSPORT_HOWTO.md) decides
            // it and we surface the state plus the actions that make sense now.
            Rectangle {
                width: optionCol.width
                height: connCol.implicitHeight + 28
                color: Theme.bgApp

                Column {
                    id: connCol
                    anchors {
                        left: parent.left; right: parent.right
                        top: parent.top; topMargin: 14
                        leftMargin: 18; rightMargin: 18
                    }
                    spacing: 10

                    Text {
                        text: settings.tr("connection")
                        font.bold: true
                        font.pixelSize: 16
                        color: Theme.primary
                        opacity: (settings.restoring || settings.switching) ? 0.45 : 1.0
                    }

                    Text {
                        width: parent.width
                        text: settings.connectionStatus
                        font.pixelSize: 13
                        color: settings.connectionStatusColor
                        opacity: (settings.restoring || settings.switching) ? 0.45 : 1.0
                        wrapMode: Text.WordWrap
                    }

                    // Contextual actions for the current situation.
                    Flow {
                        width: parent.width
                        spacing: 8
                        enabled: !settings.restoring && !settings.switching
                        opacity: (settings.restoring || settings.switching) ? 0.45 : 1.0
                        Repeater {
                            model: settings.connectionActions()
                            delegate: Rectangle {
                                height: 40
                                radius: 8
                                width: actionLabel.implicitWidth + 28
                                color: Theme.surface
                                border.color: Theme.accent
                                border.width: 1
                                Text {
                                    id: actionLabel
                                    anchors.centerIn: parent
                                    text: settings.tr(modelData.label)
                                    color: Theme.primary
                                    font.pixelSize: 13
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    enabled: !settings.restoring && !settings.switching
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: modelData.action()
                                }
                            }
                        }
                    }
                }
            }

            Repeater {
                model: settings.options
                delegate: Rectangle {
                    id: optionRow
                    // Connection-dependent options are enabled only while a
                    // Zowi is connected; the rest are always enabled. Any
                    // option that pops a message bar is locked while a message
                    // is visible, and re-evaluates its state once it clears.
                    // Some options (like restore) may have an additional
                    // enabledWhen() predicate (e.g. disable when on base firmware).
                    property bool effectiveEnabled: (!msgBar.visible) &&
                        (!settings.restoring) &&
                        (!settings.switching) &&
                        (modelData.connGated ? Robot.connected : true) &&
                        (modelData.lockedWhen === undefined || !modelData.lockedWhen()) &&
                        (!modelData.needsRegistration || Session.loadActiveZowiDeviceAddress() !== "") &&
                        (modelData.enabledWhen === undefined || modelData.enabledWhen())

                    width: optionCol.width
                    height: 76
                    // No `enabled` here: the row's MouseArea must stay alive to show the
                    // "not allowed" cursor; its click handler already checks effectiveEnabled.
                    color: (rowMouse.pressed && optionRow.effectiveEnabled) ? Theme.bgHover : (index % 2 ? Theme.surface : Theme.bgApp)
                    opacity: optionRow.effectiveEnabled ? 1.0 : Config.dimOpacity

                    MouseArea {
                        cursorShape: optionRow.effectiveEnabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
                        id: rowMouse
                        anchors.fill: parent
                        onClicked: {
                            if (!optionRow.effectiveEnabled) return
                            if (msgBar.visible) return
                            modelData.action()
                        }
                    }

                    Column {
                        anchors {
                            left: parent.left
                            leftMargin: 18
                            verticalCenter: parent.verticalCenter
                        }
                        spacing: 4
                        width: parent.width - 70

                        Text {
                            text: settings.tr(modelData.key)
                            font.bold: true
                            font.pixelSize: 16
                            color: optionRow.effectiveEnabled ? Theme.primary : Theme.fgDisabled
                        }
                        Text {
                            text: settings.tr((modelData.lockedWhen !== undefined && modelData.lockedWhen())
                                              ? modelData.lockedDesc : modelData.desc)
                            font.pixelSize: 12
                            color: optionRow.effectiveEnabled ? Theme.primary : Theme.fgDisabled
                            opacity: 0.7
                            wrapMode: Text.WordWrap
                        }
                    }

                    Text {
                        anchors {
                            right: parent.right
                            rightMargin: 18
                            verticalCenter: parent.verticalCenter
                        }
                        text: modelData.toggle !== undefined ? (modelData.toggle() ? "☑" : "☐") : "›"
                        font.pixelSize: 26
                        color: Theme.accent
                        visible: optionRow.effectiveEnabled || modelData.toggle !== undefined
                    }
                }
            }
        }
    }

    // "Delete achievements": confirmation, then back to the initial state. Rankings
    // and the rest of the app's data are not affected.
    // Colour themes: a list with a swatch preview; choosing one applies it at once and keeps it.
    Dialog {
        id: themeDialog
        modal: true
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.round(Math.min(parent ? parent.width * 0.9 : 440, 440))
        height: themeCol.implicitHeight + 48

        background: Rectangle {
            radius: 20
            color: Theme.surface
            border.color: Theme.accent
            border.width: 2
        }

        contentItem: Column {
            id: themeCol
            spacing: 12
            width: parent ? parent.width : 0

            Text {
                width: parent.width
                text: settings.tr("theme")
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 20
                font.bold: true
                color: Theme.primary
            }
            Repeater {
                model: Themes.ids
                delegate: HandButton {
                    id: themeButton
                    required property string modelData
                    readonly property var colors: Themes.colors(modelData)
                    readonly property bool selected: Themes.current === modelData
                    width: themeCol.width
                    height: 52
                    onClicked: {
                        Themes.apply(modelData)
                        Session.saveString("theme", modelData)
                        themeDialog.close()
                    }
                    contentItem: Row {
                        spacing: 10
                        leftPadding: 14
                        Text {
                            width: parent.width - 5 * 22 - 4 * 4 - 14 - 14 - 10
                            anchors.verticalCenter: parent.verticalCenter
                            text: settings.tr("theme_" + themeButton.modelData) + (themeButton.selected ? "  ✓" : "")
                            font.pixelSize: 16
                            font.bold: true
                            elide: Text.ElideRight
                            color: Theme.primary
                        }
                        Repeater {
                            model: ["bgApp", "primary", "accent", "danger", "warningText"]
                            delegate: Rectangle {
                                required property string modelData
                                anchors.verticalCenter: parent.verticalCenter
                                width: 22; height: 22; radius: 11
                                color: themeButton.colors[modelData] || "transparent"
                                border.color: Theme.border
                                border.width: 1
                            }
                        }
                    }
                    background: Rectangle {
                        radius: height / 2
                        color: themeButton.pressed ? Theme.bgHover : "transparent"
                        border.color: themeButton.selected ? Theme.primary : Theme.accent
                        border.width: themeButton.selected ? 3 : 2
                    }
                }
            }
            HandButton {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 150
                height: 44
                text: Config.btn("✖️", settings.tr("theme_close"))
                onClicked: themeDialog.close()
                contentItem: Text {
                    text: parent.text
                    color: Theme.primary
                    font.pixelSize: 15
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: height / 2
                    color: "transparent"
                    border.color: Theme.accent
                    border.width: 2
                }
            }
        }
    }

    Dialog {
        id: deleteAchievementsDialog
        modal: true
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.round(Math.min(parent ? parent.width * 0.9 : 440, 440))
        height: delCol.implicitHeight + 48

        background: Rectangle {
            radius: 20
            color: Theme.surface
            border.color: Theme.accent
            border.width: 2
        }

        contentItem: Column {
            id: delCol
            spacing: 14
            width: parent ? parent.width : 0

            Text {
                width: parent.width
                text: settings.tr("delete_achievements_title")
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 20
                font.bold: true
                color: Theme.primary
            }
            Text {
                width: parent.width
                text: settings.tr("delete_achievements_message")
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: 14
                color: Theme.primary
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12

                HandButton {
                    width: 150
                    height: 46
                    text: Config.btn("✋", settings.tr("delete_achievements_cancel"))
                    onClicked: deleteAchievementsDialog.close()
                    contentItem: Text {
                        text: parent.text
                        color: Theme.primary
                        font.pixelSize: 15
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: height / 2
                        color: "transparent"
                        border.color: Theme.accent
                        border.width: 2
                    }
                }
                HandButton {
                    width: 150
                    height: 46
                    text: Config.btn("🗑️", settings.tr("delete_achievements_confirm"))
                    onClicked: {
                        deleteAchievementsDialog.close()
                        Achievements.resetAll()
                        Projects.resetAll()   // the stars of the projects start again too
                        msgBar.show(settings.tr("delete_achievements_done"))
                    }
                    contentItem: Text {
                        text: parent.text
                        color: Theme.textInverse
                        font.pixelSize: 15
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: height / 2
                        color: Theme.error
                    }
                }
            }
        }
    }

    MessageBar {
        id: msgBar
    }

    // Confirmation before restoring the original firmware (also warns about a low
    // battery in the same dialog). Whole screen, so the back button is covered too.
    ConfirmOverlay {
        id: restoreConfirm
        parent: settings
        anchors.fill: parent
        property bool lowBattery: false
        titleText: lowBattery ? tr("restore_confirm_low_battery").arg(Robot.lowBatteryThreshold)
                              : tr("restore_confirm")
        confirmText: tr("confirm")
        cancelText: tr("cancel")
        onConfirmed: settings.startRestore(lowBattery)
    }

    // Leaving the app asks first.
    ConfirmOverlay {
        id: quitConfirm
        parent: settings
        anchors.fill: parent
        titleText: tr("quit_confirm")
        confirmText: tr("quit_confirm_yes")
        cancelText: tr("quit_confirm_no")
        onConfirmed: Qt.quit()
    }

    // Restore progress (Phase 2) + low-battery confirmation (Phase 3) rendered
    // by the shared overlay; state comes from the Connections above.
    FirmwareInstallOverlay {
        id: restoreOverlay
        anchors.fill: parent
        active: settings.restoring
        progress: settings.restoreProgress
        batteryLow: settings.batteryLow
        progressText: tr("restore_progress")
        titleText: tr("restore_battery_low").arg(Robot.lowBatteryThreshold)
        confirmText: tr("confirm")
        cancelText: tr("cancel")
    }
}
