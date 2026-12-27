import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Window 2.15
import "screens"
import "components"

ApplicationWindow {
    id: main
    visible: true
    // Window size ratio (fraction of available screen size), configurable via
    // config.json "window_size_ratio". Falls back to 0.75 if unset/invalid.
    readonly property real windowSizeRatio: parseFloat(Config.get("window_size_ratio")) || 0.75
    // Size relative to the screen the window is on (not the whole virtual
    // desktop, which on multi-monitor setups spans every screen), and never
    // below the minimum the screens are designed for. Wayland compositors (e.g.
    // LliureX/KDE) ignore client-side x/y and honour the minimum size.
    minimumWidth: 480
    minimumHeight: 360
    // Start-up size, computed once. It is also the size "Restore" goes back to
    // after maximizing (a binding would be lost once the compositor resizes us).
    readonly property real startWidth: Math.max(minimumWidth, Screen.width * windowSizeRatio)
    readonly property real startHeight: Math.max(minimumHeight, Screen.height * windowSizeRatio)
    property real normalWidth: 0
    property real normalHeight: 0
    width: startWidth
    height: startHeight
    x: Screen.virtualX + (Screen.width - startWidth) / 2
    y: Screen.virtualY + (Screen.height - startHeight) / 2
    Component.onCompleted: {
        normalWidth = startWidth
        normalHeight = startHeight
    }
    // Maximized/full screen -> windowed (double click on the title bar, or the
    // Restore button): go back to the size the app started with.
    property int previousVisibility: Window.Windowed
    onVisibilityChanged: function(newVisibility) {
        if (newVisibility === Window.Windowed && previousVisibility !== Window.Windowed
                && previousVisibility !== Window.Hidden && normalWidth > 0) {
            width = normalWidth
            height = normalHeight
            x = Screen.virtualX + (Screen.width - normalWidth) / 2
            y = Screen.virtualY + (Screen.height - normalHeight) / 2
        }
        previousVisibility = newVisibility
    }
    title: "ZowiDesktop - " + AppTitleVersion + (stack.currentItem && stack.currentItem.screenName ? " - " + stack.currentItem.screenName.replace(/Screen/g, "") : "")
    color: Theme.bgApp

    property bool paired: false
    // Wait cursor (input still reaches the screens) while a calibration is being saved
    // and celebrated, until the app is back on the screen it came from.
    property bool waitCursor: false

    // `languageTick` changes with the language, and tr() reads it, so every binding that
    // uses tr() (the dialogs' texts) is translated again when the language is changed
    // after start-up (this window is never recreated).
    property int languageTick: 0
    Connections {
        target: Translator
        function onLanguageChanged() { main.languageTick++ }
    }
    function tr(source) { languageTick; return Translator.translate("main.qml", source) }

    // Closing the window (its X button) always asks first: while a game is running
    // (Memory / Draw-the-mouths) with the game warning, otherwise with a plain
    // "leave the app?" question. Settings > Quit asks on its own and quits directly.
    readonly property bool gameRunning:
        ZowiDice.state === ZowiDice.stateShowingSequence
        || ZowiDice.state === ZowiDice.stateWaitingForUser
        || Mouths.state === Mouths.stateRoundActive
        || Mouths.state === Mouths.stateRoundSolved
    property bool quitConfirmed: false
    onClosing: function(close) {
        if (quitConfirmed) return
        close.accepted = false
        if (gameRunning)
            quitGameDialog.active = true
        else
            quitAppDialog.active = true
    }

    // Open the calibration with its standard wiring. When the trims are saved the
    // calibration is replaced by the celebration screen, which returns to the
    // screen the calibration was opened from.
    function pushCalibration() {
        var calib = stack.push("qrc:/src/views/screens/CalibrationScreen.qml")
        calib.backClicked.connect(function() { stack.pop() })
        calib.saving.connect(function() { main.waitCursor = true })
        // The robot dropped (the screen locks itself): no wait cursor; if it comes back,
        // tell the child to leave and start the calibration again.
        calib.robotLost.connect(function() { main.waitCursor = false })
        calib.robotReturned.connect(function() { rootNotice.show(main.tr("calibration_robot_back")) })
        calib.calibrated.connect(function() {
            stack.pop()
            var done = stack.push("qrc:/src/views/screens/CalibratedScreen.qml")
            done.finished.connect(function() {
                stack.pop()
                main.waitCursor = false
                Achievements.onCalibrated()   // "Equilibrista" (once); its notice shows here
            })
        })
    }

    // Push the Gamepad (PadScreen) with its standard wiring. Shared by the
    // Home gamepad tile and the project action button ("gamepad" target).
    function pushGamepad() {
        var pad = stack.push("qrc:/src/views/screens/PadScreen.qml")
        pad.backClicked.connect(function() { stack.pop() })
        pad.mouthScreenRequested.connect(function() {
            var mouth = stack.push("qrc:/src/views/screens/MouthScreen.qml")
            mouth.backClicked.connect(function() { stack.pop() })
        })
        pad.gestureScreenRequested.connect(function() {
            var gesture = stack.push("qrc:/src/views/screens/GestureScreen.qml")
            gesture.backClicked.connect(function() { stack.pop() })
        })
        pad.soundScreenRequested.connect(function() {
            var sounds = stack.push("qrc:/src/views/screens/SoundsScreen.qml")
            sounds.backClicked.connect(function() { stack.pop() })
        })
    }

    function pushTimeline() {
        var timeline = stack.push("qrc:/src/views/screens/GameTimelineScreen.qml")
        timeline.backClicked.connect(function() {
            timeline.saveSequence()
            stack.pop()
        })

        timeline.movementSelectorRequested.connect(function() {
            var selector = stack.push("qrc:/src/views/screens/MovementSelector.qml")
            selector.backClicked.connect(function() { stack.pop() })
            selector.movementSelected.connect(function(name, type) {
                timeline.onMovementSelected(name, type)
                stack.pop()
            })
        })
        
        timeline.animationSelectorRequested.connect(function() {
            var gesture = stack.push("qrc:/src/views/screens/GestureScreen.qml")
            gesture.backClicked.connect(function() { stack.pop() })
            // GestureScreen emits gestureSelected(name) when a gesture is picked.
            gesture.gestureSelected.connect(function(name) {
                timeline.addCommand("animation", name)
                stack.pop()
            })
        })

        timeline.mouthSelectorRequested.connect(function() {
            var mouth = stack.push("qrc:/src/views/screens/MouthScreen.qml")
            mouth.backClicked.connect(function() { stack.pop() })
            // MouthScreen emits mouthSelected(name) when a mouth is picked.
            mouth.mouthSelected.connect(function(name) {
                timeline.addCommand("mouth", name)
                stack.pop()
            })
        })
    }

    // Push Zowi Dice game screen
    function pushZowiDice() {
        var dice = stack.push("qrc:/src/views/screens/GameMemoryScreen.qml")
        dice.backClicked.connect(function() { stack.pop() })
    }

    // Push Draw-the-mouths ("Pintabocas") game screen
    function pushMouths() {
        var mouths = stack.push("qrc:/src/views/screens/GameMouthsScreen.qml")
        mouths.backClicked.connect(function() { stack.pop() })
    }

    // The app start counts once per launch (second launch / days of use), as soon
    // as the Home screen exists so the unlock notice has somewhere to appear.
    property bool achievementsStartLogged: false

    function connectHome(home) {
        if (!achievementsStartLogged) {
            achievementsStartLogged = true
            Qt.callLater(function() { Achievements.appStarted() })
        }
        home.settingsClicked.connect(function() {
            var settings = stack.push("qrc:/src/views/screens/SettingsScreen.qml")
            connectSettings(settings)
        })
        home.achievementsClicked.connect(function() {
            var ach = stack.push("qrc:/src/views/screens/AchievementsScreen.qml")
            ach.backClicked.connect(function() { stack.pop() })
        })
        home.gamepadClicked.connect(function() { pushGamepad() })
        home.zowiSaysClicked.connect(function() { pushZowiDice() })
        home.timelineClicked.connect(function() { pushTimeline() })
        home.mouthsClicked.connect(function() { pushMouths() })
        home.mouthEditorClicked.connect(function() {
            var editor = stack.push("qrc:/src/views/screens/MouthEditorScreen.qml")
            editor.backClicked.connect(function() { stack.pop() })
        })
        home.projectRequested.connect(function(projectId) {
            var project = stack.push("qrc:/src/views/screens/ProjectScreen.qml",
                                     { projectId: projectId })
            project.backClicked.connect(function() { stack.pop() })
            project.actionRequested.connect(function(target) {
                // Third project button: pop back to Home, then open the
                // destination screen (back from it returns to Home).
                stack.pop()
                if (target === "gamepad") {
                    pushGamepad()
                } else if (target === "calibration") {
                    pushCalibration()
                } else if (target === "mouth_editor") {
                    var editor = stack.push("qrc:/src/views/screens/MouthEditorScreen.qml")
                    editor.backClicked.connect(function() { stack.pop() })
                } else {
                    console.warn("main.qml: unknown project action target:", target)
                }
            })
        })
        // DEV: temporary navigation
        home.goSplash.connect(function() {
            Session.saveWizardDismissed(false)
            stack.replace("qrc:/src/views/screens/SplashScreen.qml")
            var splash = stack.currentItem
            connectSplash(splash)
        })
        home.goWelcome.connect(function() {
            Session.saveWizardDismissed(false)
            stack.replace("qrc:/src/views/screens/WelcomeScreen.qml")
            var welcome = stack.currentItem
            connectWelcome(welcome)
        })
    }

    function connectSettings(settings) {
        settings.keyboardGlobal = keyControl.userEnabled
        settings.keyboardGlobalChanged2.connect(function(on) {
            keyControl.userEnabled = on
            Session.saveString("keyboardGlobalControl", on ? "true" : "false")
        })
        settings.gamepadSupported = Gamepad.supported
        settings.gamepadGlobal = padControl.userEnabled
        settings.gamepadGlobalChanged2.connect(function(on) {
            padControl.userEnabled = on
            Session.saveString("gamepadGlobalControl", on ? "true" : "false")
        })
        settings.backClicked.connect(function() {
            stack.pop()
        })
        settings.calibrationRequested.connect(function() {
            pushCalibration()
        })
        settings.languageRequested.connect(function() {
            // Back to the splash screen, where the language is chosen. Replace the
            // whole stack (null target) so "Continue" starts a clean Home -> the
            // registered Zowi, the wizard flag and the connection are untouched.
            stack.replace(null, "qrc:/src/views/screens/SplashScreen.qml")
            connectSplash(stack.currentItem)
        })
        settings.renameRequested.connect(function() {
            var rename = stack.push("qrc:/src/views/screens/WizardRenameScreen.qml")
            rename.backClicked.connect(function() { stack.pop() })
            rename.renamed.connect(function(name) {
                Session.saveActiveZowiName(name)
                stack.pop()
            })
        })
        settings.forgetCompleted.connect(function() {
            var welcome = stack.replace("qrc:/src/views/screens/WelcomeScreen.qml")
            connectWelcome(welcome)
        })
    }

    // The user chose to use the Zowi plugged in by USB instead of the registered
    // one: forget the registration WITHOUT touching either robot (the usual
    // "forget" would try to rename whichever robot answers) and start the wizard,
    // which registers the connected one.
    function registerOtherUsbZowi() {
        Session.clearActive()
        Session.saveWizardDismissed(false)
        Robot.setTransportPreference(Robot.TransportAuto)
        Robot.clearUsbMismatch()
        stack.replace(null, "qrc:/src/views/screens/WelcomeScreen.qml")
        connectWelcome(stack.currentItem)
    }

    function connectSplash(splash) {
        splash.splashFinished.connect(function() {
            console.log("main.qml: splashFinished, hasDismissedWizard:", Session.hasDismissedWizard(), "deviceAddress:", Session.loadActiveZowiDeviceAddress())
            if (Session.hasDismissedWizard() || Session.loadActiveZowiDeviceAddress() !== "") {
                console.log("main.qml: going to HomeScreen")
                var home = stack.replace("qrc:/src/views/screens/HomeScreen.qml")
                connectHome(home)
                return
            }
            console.log("main.qml: going to WelcomeScreen")
            var welcome = stack.replace("qrc:/src/views/screens/WelcomeScreen.qml")
            connectWelcome(welcome)
        })
        splash.quitRequested.connect(function() { Qt.quit() })
    }

    function connectWelcome(welcome) {
        welcome.startWizard.connect(function() {
            if (Robot.connected || Robot.connecting)
                Robot.disconnectFromDevice()
            Session.clearActiveWithContent()
            var wizard = stack.push("qrc:/src/views/screens/WizardScreen.qml")
            wizard.startClicked.connect(function() {
                // Respect the transport chosen in the wizard when both Bluetooth
                // and USB are present. Otherwise use the default path.
                if (Robot.usbAvailable && !Robot.bluetoothAvailable) {
                    var usbFound = stack.push("qrc:/src/views/screens/WizardFoundScreen.qml")
                    usbFound.usbMode = true
                    usbFound.pairingAttemptChanged.connect(function() {
                        wizardBusy = usbFound.pairingAttempt
                    })
                    usbFound.backClicked.connect(function() { wizardBusy = false; stack.pop() })
                    usbFound.paired.connect(function() {
                        finishRegistration()
                    })
                    return
                }
                if (Robot.bluetoothAvailable && Robot.usbAvailable && wizard.chosenTransport === Robot.TransportUsb) {
                    var usbFound = stack.push("qrc:/src/views/screens/WizardFoundScreen.qml")
                    usbFound.usbMode = true
                    usbFound.pairingAttemptChanged.connect(function() {
                        wizardBusy = usbFound.pairingAttempt
                    })
                    usbFound.backClicked.connect(function() { wizardBusy = false; stack.pop() })
                    usbFound.paired.connect(function() {
                        finishRegistration()
                    })
                    return
                }
                var scan = stack.push("qrc:/src/views/screens/ScanScreen.qml")
                scan.back.connect(function() { stack.pop() })
                scan.deviceSelected.connect(function() {
                    var found = stack.push("qrc:/src/views/screens/WizardFoundScreen.qml")
                    found.pairingAttemptChanged.connect(function() {
                        wizardBusy = found.pairingAttempt
                    })
                    found.backClicked.connect(function() { wizardBusy = false; stack.pop() })
                    found.paired.connect(function() {
                        finishRegistration()
                    })
                })
            })
            wizard.dismissed.connect(function() {
                Session.saveWizardDismissed(true)
                var home = stack.replace(null, "qrc:/src/views/screens/HomeScreen.qml")
                connectHome(home)
            })
        })
        welcome.knowMoreClicked.connect(function() {
            var locale = Translator.currentLocale().substring(0, 2)
            Qt.openUrlExternally(Config.get("know_more") + "/" + locale)
        })
    }

    // Shared end-of-registration step: after a Zowi is paired/connected (Bt or
    // USB), skip the rename wizard if it already has a non-default name and go
    // straight to Home; otherwise show the rename wizard.
    function finishRegistration() {
        // Persist the registration so the situation state machine reports
        // Connected (not Unregistered) and SettingsScreen shows the live link.
        console.log("[finishRegistration] deviceAddress=", Robot.deviceAddress,
                    "activeTransport=", Robot.activeTransport,
                    "connected=", Robot.connected)
        var addr = Robot.deviceAddress
        if (addr && addr !== "")
            Session.saveActiveZowiDeviceAddress(addr)
        Session.saveActiveZowiTransport(Robot.activeTransport === Robot.TransportUsb ? "usb" : "bt")
        Session.saveWizardDismissed(true)
        // Recompute the situation so SettingsScreen reflects a live connection.
        Robot.refreshTransports()

        if (!Robot.deviceName) {
            _waitForName(function() { _routeAfterNameCheck() })
            return
        }
        _routeAfterNameCheck()
    }

    // The registration ends on Home with replace(null, …): the whole stack is cleared, so
    // the Welcome, Wizard, Scan and Found screens do not stay alive underneath (TB22: a
    // Scan screen left alive saved an empty address on every reconnect).
    function _routeAfterNameCheck() {
        var defaultName = Config.get("zowi_default_name") || "Zowi"
        var special = (Robot.deviceName === "#" || Robot.deviceName === "$")
        if (!special && Robot.deviceName && Robot.deviceName.toLowerCase() !== defaultName.toLowerCase()) {
            Session.saveActiveZowiName(Robot.deviceName)
            rootNotice.show(tr("already_named").arg(Robot.deviceName))
            homeTransitionTimer.start()
            return
        }
        var rename = stack.push("qrc:/src/views/screens/WizardRenameScreen.qml")
        rename.usbMode = Robot.usbAvailable && !Robot.bluetoothAvailable
        rename.backClicked.connect(function() { stack.pop() })
        rename.renamed.connect(function(name) {
            Session.saveActiveZowiName(name)
            var home = stack.replace(null, "qrc:/src/views/screens/HomeScreen.qml")
            connectHome(home)
        })
    }

    function _waitForName(callback) {
        var done = false
        var handler = function() {
            if (!done && Robot.deviceName) {
                done = true
                Robot.deviceChanged.disconnect(handler)
                callback()
            }
        }
        Robot.deviceChanged.connect(handler)
        var safetyTimer = Qt.createQmlObject(
            'import QtQuick 2.15; Timer { interval: 5000; repeat: false }', main)
        safetyTimer.triggered.connect(function() {
            if (!done) {
                done = true
                Robot.deviceChanged.disconnect(handler)
                safetyTimer.destroy()
                callback()
            }
        })
        safetyTimer.start()
    }

    // A connected robot named "#" (not baptized) shows as "Unknown" in the status
    // bar. After a short while the app names it with the default name ("Zowi")
    // and opens the rename screen so the child can choose a real name. Once per
    // connection, only for a registered robot, and never while a rename screen
    // is already open.
    property bool _unnamedHandled: false
    function checkUnnamed() {
        if (Robot.connected && Robot.deviceName === "#" && !main._unnamedHandled
                && Session.loadActiveZowiDeviceAddress() !== "")
            unnamedTimer.start()
        else
            unnamedTimer.stop()
    }
    // Another app or program may have renamed the robot since it was registered:
    // whenever the connected robot reports its name, keep the session in step.
    // ("#" and "$" are start-up names, not real names: checkUnnamed handles them.)
    function syncRobotName() {
        var name = Robot.deviceName
        if (!Robot.connected || !name || name === "#" || name === "$") return
        if (Robot.usbMismatch === true) return                  // not the registered robot
        if (Session.loadActiveZowiDeviceAddress() === "") return // nothing registered
        if (Session.loadActiveZowiName() !== name)
            Session.saveActiveZowiName(name)
    }
    Connections {
        target: Robot
        function onDeviceChanged() { main.syncRobotName(); main.checkUnnamed() }
        function onConnectedChanged() {
            if (!Robot.connected) main._unnamedHandled = false
            main.syncRobotName()
            main.checkUnnamed()
        }
    }
    Timer {
        id: unnamedTimer
        interval: 4000
        onTriggered: {
            if (!Robot.connected || Robot.deviceName !== "#" || Robot.restoring) return
            var cur = stack.currentItem
            if (cur && cur.renameDone !== undefined) return   // already on the rename screen
            main._unnamedHandled = true
            var def = Config.get("zowi_default_name") || "Zowi"
            Robot.sendData("R " + def + "\r")
            Robot.setDeviceName(def)
            Session.saveActiveZowiName(def)
            var rename = stack.push("qrc:/src/views/screens/WizardRenameScreen.qml")
            rename.backClicked.connect(function() { stack.pop() })
            rename.renamed.connect(function(name) {
                Session.saveActiveZowiName(name)
                stack.pop()
            })
        }
    }

    // Keyboard control from any screen (Settings option): the keys that no control
    // used reach this handler through the stack.
    GlobalKeyControl {
        id: keyControl
        onKeyIcon: function(source) { keyEffect.play(source) }
        onKeyNotice: function(text) { rootNotice.show(text, Theme.bgKeyNotice, Theme.textKeyNotice, parseInt(Config.get("key_notice_duration")) || 1200) }
        screenName: stack.currentItem && stack.currentItem.screenName ? stack.currentItem.screenName : ""
        // Dialogs live in the overlay, outside the stack, so their keys never get here.
    }

    // Game controller (SDL2, `Gamepad`). On the Gamepad screen it always works, through
    // PadScreen.pressToken, with the same rules and lights as the keys. Elsewhere it
    // needs its Settings option ("from any screen"), handled by a second
    // GlobalKeyControl. Nothing reaches the robot while the window is not active or a
    // dialog holds the focus (the focus is outside the stack).
    function isInside(item, ancestor) {
        for (var p = item; p; p = p.parent)
            if (p === ancestor) return true
        return false
    }
    readonly property bool gamepadInputAllowed: Qt.application.state === Qt.ApplicationActive
                                                 && isInside(activeFocusItem, stack)
    onGamepadInputAllowedChanged: if (!gamepadInputAllowed) Gamepad.releaseAll()

    GlobalKeyControl {
        id: padControl
        sessionKey: "gamepadGlobalControl"
        configKey: "gamepad_global_control"
        blocked: !main.gamepadInputAllowed
        onKeyIcon: function(source) { keyEffect.play(source) }
        onKeyNotice: function(text) { rootNotice.show(text, Theme.bgKeyNotice, Theme.textKeyNotice, parseInt(Config.get("key_notice_duration")) || 1200) }
        screenName: stack.currentItem && stack.currentItem.screenName ? stack.currentItem.screenName : ""
    }

    Connections {
        target: Gamepad
        function onPressed(token) {
            if (!main.gamepadInputAllowed) return
            var screen = stack.currentItem
            if (screen && screen.screenName === "PadScreen" && screen.pressToken) {
                screen.pressToken(token, "pad:" + token)
                return
            }
            padControl.pressToken(token, "pad:" + token)
        }
        function onReleased(token) {
            var screen = stack.currentItem
            if (screen && screen.releaseId) screen.releaseId("pad:" + token)
            padControl.releaseId("pad:" + token)
        }
        function onPlugged(name) { rootNotice.show(main.tr("gamepad_connected")) }
        function onUnplugged() { rootNotice.show(main.tr("gamepad_disconnected")) }
    }

    StackView {
        id: stack
        anchors.fill: parent
        focus: true
        Keys.onPressed: function(event) { keyControl.handlePressed(event) }
        Keys.onReleased: function(event) { keyControl.handleReleased(event) }
        initialItem: SplashScreen {
            Component.onCompleted: connectSplash(this)
        }
    }

    Timer {
        id: homeTransitionTimer
        interval: 800
        onTriggered: {
            var home = stack.replace(null, "qrc:/src/views/screens/HomeScreen.qml")
            connectHome(home)
        }
    }

    // Wait-cursor state. True while the app cannot respond: a connection
    // attempt (the USB identity probe runs on a timer now, so it no longer
    // blocks the GUI), a firmware restore, the pairing attempt of the wizard,
    // or the short home transition.
    property bool wizardBusy: false
    // A restore waiting for the low-battery confirmation is not busy: the
    // dialog must be clickable and show the normal cursor.
    property bool busy: Robot.connecting || (Robot.restoring && !Robot.awaitingBatteryConfirm)
                        || homeTransitionTimer.running
                        || wizardBusy

    DevOverlay {
    }

    // Run-time switches of the achievements layer, announced in the message bar
    // (blue background, yellow letters). Ctrl+Shift+L: do achievements lock content
    // (gamepad movements, Mouths Editor, projects)? Ctrl+Shift+A: is the whole layer on?
    // They only act when `achievements_allow_shortcuts` is true; otherwise each one
    // says so in the message bar, and whether the system or the factory value decides it.
    function adminShortcutsOffText() {
        var locks = Config.adminLocks
        for (var i = 0; i < locks.length; ++i)
            if (locks[i].id === "shortcuts")
                return tr(locks[i].bySystem ? "admin_shortcuts_off_system" : "admin_shortcuts_off_default")
        return tr("admin_shortcuts_off_default")
    }
    function runAdminShortcut(toggle, onKey, offKey) {
        if (!Achievements.shortcutsAllowed) {
            rootNotice.show(adminShortcutsOffText())
            return
        }
        rootNotice.show(tr(toggle() ? onKey : offKey), Theme.bgNotice, Theme.textNotice)
    }
    Shortcut {
        sequence: "Ctrl+Shift+L"
        context: Qt.WindowShortcut
        onActivated: runAdminShortcut(function() { return Achievements.toggleLockContent() },
                                      "achievements_lock_on", "achievements_lock_off")
    }
    // Ctrl+Shift+Q: does failing a project quiz block it for a while? (run-time only)
    Shortcut {
        sequence: "Ctrl+Shift+Q"
        context: Qt.WindowShortcut
        onActivated: runAdminShortcut(function() { return Projects.toggleQuizBlocking() },
                                      "quiz_block_on", "quiz_block_off")
    }
    Shortcut {
        sequence: "Ctrl+Shift+A"
        context: Qt.WindowShortcut
        onActivated: runAdminShortcut(function() { return Achievements.toggleEnabled() },
                                      "achievements_layer_on", "achievements_layer_off")
    }

    // Toggle the DEV overlay from every screen (Ctrl+D). Captured at window
    // scope so it works regardless of which screen has active focus, without
    // colliding with typing the letter "d" (e.g. in the rename field).
    Shortcut {
        sequence: "Ctrl+D"
        context: Qt.WindowShortcut
        onActivated: Config.devOverlayVisible = !Config.devOverlayVisible
    }

    KeyEffect { id: keyEffect }

    MessageBar {
        id: rootNotice
    }

    // Achievements layer: the "You have unlocked ..." notice (queued when several
    // arrive together) and the hint shown when a locked control is pressed.
    AchievementTexts { id: achievementTexts }
    AchievementUnlockDialog { id: achievementDialog }

    ConfirmOverlay {
        id: quitGameDialog
        anchors.fill: parent
        z: 200
        titleText: main.tr("quit_game_question")
        confirmText: main.tr("quit_game_close")
        cancelText: main.tr("quit_game_stay")
        onConfirmed: {
            ZowiDice.resetGame()
            Mouths.resetGame()
            main.quitConfirmed = true
            main.close()
        }
    }

    ConfirmOverlay {
        id: quitAppDialog
        anchors.fill: parent
        z: 200
        titleText: main.tr("quit_confirm")
        confirmText: main.tr("quit_confirm_yes")
        cancelText: main.tr("quit_confirm_no")
        onConfirmed: {
            main.quitConfirmed = true
            main.close()
        }
    }

    // TB13: a different Zowi than the registered one answered on the USB cable.
    // Asks on whatever screen the user is; nothing changes until they confirm.
    ConfirmOverlay {
        id: usbMismatchDialog
        anchors.fill: parent
        z: 200
        confirmText: main.tr("usb_mismatch_register")
        cancelText: main.tr("usb_mismatch_keep")
        onConfirmed: main.registerOtherUsbZowi()
    }

    // A firmware install stopped after the robot was touched: it may have lost its
    // program. Say what to do, on any screen (one information dialog, no choice).
    ConfirmOverlay {
        id: restoreInterruptedDialog
        anchors.fill: parent
        z: 200
        titleText: main.tr("restore_interrupted")
        confirmText: main.tr("restore_interrupted_ok")
    }
    Connections {
        target: Robot
        function onFirmwareRestoreInterrupted() { restoreInterruptedDialog.active = true }
    }

    Connections {
        target: Robot
        function onUsbIdentityMismatch() {
            usbMismatchDialog.titleText = main.tr("usb_mismatch_question")
                .arg(Robot.usbMismatchName || "?")
                .arg(Session.loadActiveZowiName() || "?")
            usbMismatchDialog.active = true
        }
    }
    Connections {
        target: Achievements
        function onAchievementUnlocked(id) {
            if (Achievements.notifyEnabled) achievementDialog.show(id)
        }
        function onLockedHint(id) {
            rootNotice.show(tr("achievement_locked_hint").arg(achievementTexts.title(id))
                                .arg(achievementTexts.condition(id)))
        }
    }

    // A second copy was started (`single_instance`): bring this window forward and say so.
    Connections {
        target: SingleInstance
        function onOtherInstanceStarted() {
            if (main.visibility === Window.Minimized) main.showNormal()
            main.raise()
            main.requestActivate()
            rootNotice.show(tr("already_open"))
        }
    }

    // Low battery: warn once each time the robot's level drops below the
    // threshold (Robot re-arms it when the battery recovers or on disconnect).
    Connections {
        target: Robot
        function onLowBatteryDetected(level) {
            rootNotice.show(tr("low_battery_notice").arg(level),
                            Theme.error)
        }
    }

    // Hourglass overlay: while `busy` is true the wait cursor is shown and
    // every input event is swallowed, so the user gets feedback instead of a
    // seemingly frozen window.
    MouseArea {
        anchors.fill: parent
        z: 10000
        visible: busy
        hoverEnabled: true
        acceptedButtons: Qt.AllButtons
        cursorShape: Qt.WaitCursor
    }

    // Wait cursor only: it does not take mouse buttons, so taps still pass through.
    MouseArea {
        anchors.fill: parent
        z: 10001
        visible: main.waitCursor
        hoverEnabled: true
        acceptedButtons: Qt.NoButton
        cursorShape: Qt.WaitCursor
    }
}
