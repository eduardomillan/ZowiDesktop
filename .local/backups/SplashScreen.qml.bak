// SplashScreen: initial screen shown on app launch (also reached from
// Settings -> Language). Same look and structure as WelcomeScreen: one compact
// group centred in the window (Zowi image, title, "Desktop", Continue / Quit
// pills, a row of language pills with their flag, and the "no connection"
// notice), with the image as the only elastic piece. Sizes scale with the
// window (see `unit`) between sane limits. Everything is in logical pixels and
// there is no popup, so it behaves the same on X11 and Wayland (incl.
// fractional scaling).
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "../components"

FocusScope {
    id: splash

    signal splashFinished()
    signal quitRequested()

    // Read by main.qml for the window title.
    property string screenName: "SplashScreen"
    property bool _resetNoZowi: false
    focus: true

    readonly property color primary: Theme.primary
    readonly property color accent: Theme.accent
    readonly property color accentPressed: Theme.accentPressed
    readonly property color hover: Theme.bgHover

    function clamp(v, lo, hi) { return Math.max(lo, Math.min(hi, v)) }
    readonly property real unit: Math.min(width, height)
    readonly property int margin: Math.round(clamp(unit * 0.03, 10, 28))
    readonly property int gap: Math.round(clamp(unit * 0.025, 8, 20))      // 15 at 600
    readonly property int imageSize: Math.round(clamp(unit * 0.44, 110, 420)) // 264 at 600 (max; shrinks if short)
    readonly property int titleSize: Math.round(clamp(unit * 0.06, 26, 64))  // 36 at 600
    readonly property int taglineSize: Math.round(clamp(unit * 0.027, 13, 24)) // 16 at 600
    readonly property int pillHeight: Math.round(clamp(unit * 0.075, 38, 52)) // 45 at 600
    readonly property int pillWidth: Math.round(clamp(width * 0.15, 130, 200)) // 154 at 1024
    readonly property int chipHeight: Math.round(clamp(unit * 0.058, 30, 40))
    readonly property int chipFont: Math.round(clamp(unit * 0.023, 12, 17))
    readonly property bool stackButtons: width < 2 * pillWidth + gap + 2 * margin
    readonly property bool wideChips: width - 2 * margin >= 640

    readonly property var languages: [
        { text: "Español", locale: "es_ES" },
        { text: "Valencià", locale: "ca_ES" },
        { text: "English", locale: "en_US" },
        { text: "Français", locale: "fr_FR" },
        { text: "Български", locale: "bg_BG" }
    ]
    property string currentLocale: Translator.currentLocale()
    // No Bluetooth and no USB: show the notice. (A property so previews can force it.)
    property bool noticeVisible: !Robot.bluetoothAvailable && !Robot.usbAvailable

    // Reading `_rev` makes every text binding that calls tr() re-evaluate when
    // the language changes, so the screen is translated in place (no reload).
    property int _rev: 0
    function tr(source) { var r = _rev; return Translator.translate("SplashScreen.qml", source) }

    Keys.onReturnPressed: splash.splashFinished()
    Keys.onEnterPressed: splash.splashFinished()

    // ---- Logo animation -------------------------------------------------
    // One random short animation 1 s after opening, and again on each click,
    // but clicks are ignored for `splash_anim_cooldown` ms after one starts.
    // Every animation starts and ends at the neutral values (rotation 0,
    // scale 1, opacity 1, shift 0, flip 0, stretch 1/1). Order is a shuffled bag: all
    // fifteen play before any repeats, and never the same one twice in a row.
    // When the cool-down ends the robot flashes (see readyFlash).
    readonly property int animCount: 15
    property bool animBusy: false
    property var _bag: []
    property int _lastAnim: -1
    readonly property int animDelay: { var v = parseInt(Config.get("splash_anim_delay")); return isNaN(v) ? 1000 : Math.max(0, v) }
    readonly property int animCooldown: { var v = parseInt(Config.get("splash_anim_cooldown")); return isNaN(v) ? 3000 : Math.max(0, v) }
    readonly property bool animEnabled: Config.get("splash_anim_enabled") !== "false"

    function _nextAnim() {
        if (_bag.length === 0) {
            var b = []
            for (var n0 = 0; n0 < splash.animCount; ++n0) b.push(n0)
            for (var i = b.length - 1; i > 0; --i) {
                var j = Math.floor(Math.random() * (i + 1))
                var t = b[i]; b[i] = b[j]; b[j] = t
            }
            if (b[b.length - 1] === _lastAnim) {   // popped from the end: avoid a repeat
                var k = Math.floor(Math.random() * (b.length - 1))
                t = b[b.length - 1]; b[b.length - 1] = b[k]; b[k] = t
            }
            _bag = b
        }
        var n = _bag.pop()
        _lastAnim = n
        return n
    }

    function playLogo() {
        if (animBusy || !animEnabled) return
        if (readyFlash.running) {   // clicked during the flash: drop it cleanly
            readyFlash.stop()
            logo.scale = 1
            halo.opacity = 0
        }
        animBusy = true
        cooldownTimer.restart()
        _anims()[_nextAnim()].restart()
    }

    function _anims() {
        return [jumpAnim, wobbleAnim, pulseAnim, spinAnim, danceAnim, surpriseAnim,
                nodAnim, shakeNoAnim, hopsAnim, blinkAnim, curiousAnim, squashAnim,
                mirrorAnim, leapAnim, waddleAnim]
    }

    // The cool-down is over: the robot flashes (a quick pop and a halo that fades
    // out) to say it can be clicked again. Skipped if an animation is still
    // running (a short `splash_anim_cooldown`), so they never fight over the scale.
    function _cooldownOver() {
        animBusy = false
        var list = _anims()
        for (var i = 0; i < list.length; ++i) if (list[i].running) return
        readyFlash.restart()
    }

    Timer { id: startTimer; interval: splash.animDelay; onTriggered: splash.playLogo() }
    Timer { id: cooldownTimer; interval: splash.animCooldown; onTriggered: splash._cooldownOver() }

    // 1. Jump: crouch, leap, bounce on landing.
    SequentialAnimation {
        id: jumpAnim
        NumberAnimation { target: stretch; property: "yScale"; to: 0.88; duration: 120; easing.type: Easing.OutQuad }
        ParallelAnimation {
            NumberAnimation { target: stretch; property: "yScale"; to: 1.06; duration: 160 }
            NumberAnimation { target: shift; property: "y"; to: -logo.height * 0.12; duration: 160; easing.type: Easing.OutQuad }
        }
        ParallelAnimation {
            NumberAnimation { target: shift; property: "y"; to: 0; duration: 320; easing.type: Easing.OutBounce }
            NumberAnimation { target: stretch; property: "yScale"; to: 1; duration: 320 }
        }
    }

    // 2. Wobble: damped side-to-side sway.
    SequentialAnimation {
        id: wobbleAnim
        NumberAnimation { target: logo; property: "rotation"; to: 9; duration: 120; easing.type: Easing.OutQuad }
        NumberAnimation { target: logo; property: "rotation"; to: -9; duration: 220; easing.type: Easing.InOutQuad }
        NumberAnimation { target: logo; property: "rotation"; to: 5; duration: 180; easing.type: Easing.InOutQuad }
        NumberAnimation { target: logo; property: "rotation"; to: -2; duration: 140; easing.type: Easing.InOutQuad }
        NumberAnimation { target: logo; property: "rotation"; to: 0; duration: 100 }
    }

    // 3. Heartbeat: two quick pulses.
    SequentialAnimation {
        id: pulseAnim
        NumberAnimation { target: logo; property: "scale"; to: 1.08; duration: 120; easing.type: Easing.OutQuad }
        NumberAnimation { target: logo; property: "scale"; to: 1.0; duration: 120; easing.type: Easing.InQuad }
        NumberAnimation { target: logo; property: "scale"; to: 1.12; duration: 140; easing.type: Easing.OutQuad }
        NumberAnimation { target: logo; property: "scale"; to: 1.0; duration: 220; easing.type: Easing.InOutQuad }
    }

    // 4. Spin: one full turn around the vertical axis, like a coin.
    SequentialAnimation {
        id: spinAnim
        NumberAnimation { target: flip; property: "angle"; from: 0; to: 360; duration: 800; easing.type: Easing.InOutCubic }
        PropertyAction { target: flip; property: "angle"; value: 0 }
    }

    // 5. Dance: little hops to the left and to the right, leaning.
    SequentialAnimation {
        id: danceAnim
        ParallelAnimation {
            NumberAnimation { target: shift; property: "x"; to: -logo.width * 0.04; duration: 150 }
            NumberAnimation { target: logo; property: "rotation"; to: -7; duration: 150 }
            SequentialAnimation {
                NumberAnimation { target: shift; property: "y"; to: -10; duration: 75; easing.type: Easing.OutQuad }
                NumberAnimation { target: shift; property: "y"; to: 0; duration: 75; easing.type: Easing.InQuad }
            }
        }
        ParallelAnimation {
            NumberAnimation { target: shift; property: "x"; to: logo.width * 0.04; duration: 250 }
            NumberAnimation { target: logo; property: "rotation"; to: 7; duration: 250 }
            SequentialAnimation {
                NumberAnimation { target: shift; property: "y"; to: -10; duration: 125; easing.type: Easing.OutQuad }
                NumberAnimation { target: shift; property: "y"; to: 0; duration: 125; easing.type: Easing.InQuad }
            }
        }
        ParallelAnimation {
            NumberAnimation { target: shift; property: "x"; to: 0; duration: 150 }
            NumberAnimation { target: logo; property: "rotation"; to: 0; duration: 150 }
        }
    }

    // 6. Surprise: stretches upwards, trembles for an instant, settles back.
    SequentialAnimation {
        id: surpriseAnim
        NumberAnimation { target: stretch; property: "yScale"; to: 1.14; duration: 140; easing.type: Easing.OutQuad }
        SequentialAnimation {
            loops: 3
            NumberAnimation { target: shift; property: "x"; to: 4; duration: 40 }
            NumberAnimation { target: shift; property: "x"; to: -4; duration: 80 }
            NumberAnimation { target: shift; property: "x"; to: 0; duration: 40 }
        }
        NumberAnimation { target: stretch; property: "yScale"; to: 1; duration: 260; easing.type: Easing.OutBack }
    }

    // 7. Nod ("yes"): bow twice, squashing from the top.
    SequentialAnimation {
        id: nodAnim
        NumberAnimation { target: stretch; property: "yScale"; to: 0.88; duration: 160; easing.type: Easing.OutQuad }
        NumberAnimation { target: stretch; property: "yScale"; to: 1; duration: 160; easing.type: Easing.InOutQuad }
        NumberAnimation { target: stretch; property: "yScale"; to: 0.84; duration: 180; easing.type: Easing.OutQuad }
        NumberAnimation { target: stretch; property: "yScale"; to: 1; duration: 260; easing.type: Easing.OutBack }
    }

    // 8. Shake ("no"): quick side to side with a little tilt.
    SequentialAnimation {
        id: shakeNoAnim
        ParallelAnimation {
            NumberAnimation { target: shift; property: "x"; to: -9; duration: 90; easing.type: Easing.OutQuad }
            NumberAnimation { target: logo; property: "rotation"; to: -4; duration: 90 }
        }
        ParallelAnimation {
            NumberAnimation { target: shift; property: "x"; to: 9; duration: 160; easing.type: Easing.InOutQuad }
            NumberAnimation { target: logo; property: "rotation"; to: 4; duration: 160 }
        }
        ParallelAnimation {
            NumberAnimation { target: shift; property: "x"; to: -7; duration: 150; easing.type: Easing.InOutQuad }
            NumberAnimation { target: logo; property: "rotation"; to: -3; duration: 150 }
        }
        ParallelAnimation {
            NumberAnimation { target: shift; property: "x"; to: 0; duration: 100; easing.type: Easing.OutQuad }
            NumberAnimation { target: logo; property: "rotation"; to: 0; duration: 100 }
        }
    }

    // 9. Three little hops, each lower than the last.
    SequentialAnimation {
        id: hopsAnim
        NumberAnimation { target: shift; property: "y"; to: -logo.height * 0.10; duration: 150; easing.type: Easing.OutQuad }
        NumberAnimation { target: shift; property: "y"; to: 0; duration: 150; easing.type: Easing.InQuad }
        NumberAnimation { target: shift; property: "y"; to: -logo.height * 0.065; duration: 130; easing.type: Easing.OutQuad }
        NumberAnimation { target: shift; property: "y"; to: 0; duration: 130; easing.type: Easing.InQuad }
        NumberAnimation { target: shift; property: "y"; to: -logo.height * 0.03; duration: 110; easing.type: Easing.OutQuad }
        NumberAnimation { target: shift; property: "y"; to: 0; duration: 110; easing.type: Easing.InQuad }
    }

    // 10. Blink: fades out and in twice, like a flickering light.
    SequentialAnimation {
        id: blinkAnim
        NumberAnimation { target: logo; property: "opacity"; to: 0.2; duration: 140 }
        NumberAnimation { target: logo; property: "opacity"; to: 1; duration: 140 }
        NumberAnimation { target: logo; property: "opacity"; to: 0.2; duration: 140 }
        NumberAnimation { target: logo; property: "opacity"; to: 1; duration: 220 }
    }

    // 11. Curious: tilts one way, holds, then the other, as if asking a question.
    SequentialAnimation {
        id: curiousAnim
        ParallelAnimation {
            NumberAnimation { target: logo; property: "rotation"; to: -12; duration: 260; easing.type: Easing.OutQuad }
            NumberAnimation { target: logo; property: "scale"; to: 1.04; duration: 260 }
        }
        PauseAnimation { duration: 220 }
        NumberAnimation { target: logo; property: "rotation"; to: 12; duration: 360; easing.type: Easing.InOutQuad }
        PauseAnimation { duration: 220 }
        ParallelAnimation {
            NumberAnimation { target: logo; property: "rotation"; to: 0; duration: 260; easing.type: Easing.InOutQuad }
            NumberAnimation { target: logo; property: "scale"; to: 1; duration: 260 }
        }
    }

    // 12. Squash: like an accordion, wide and short, then narrow and tall.
    SequentialAnimation {
        id: squashAnim
        ParallelAnimation {
            NumberAnimation { target: stretch; property: "xScale"; to: 1.14; duration: 150; easing.type: Easing.OutQuad }
            NumberAnimation { target: stretch; property: "yScale"; to: 0.88; duration: 150; easing.type: Easing.OutQuad }
        }
        ParallelAnimation {
            NumberAnimation { target: stretch; property: "xScale"; to: 0.9; duration: 200; easing.type: Easing.InOutQuad }
            NumberAnimation { target: stretch; property: "yScale"; to: 1.1; duration: 200; easing.type: Easing.InOutQuad }
        }
        ParallelAnimation {
            NumberAnimation { target: stretch; property: "xScale"; to: 1.08; duration: 180; easing.type: Easing.InOutQuad }
            NumberAnimation { target: stretch; property: "yScale"; to: 0.94; duration: 180; easing.type: Easing.InOutQuad }
        }
        ParallelAnimation {
            NumberAnimation { target: stretch; property: "xScale"; to: 1; duration: 240; easing.type: Easing.OutBack }
            NumberAnimation { target: stretch; property: "yScale"; to: 1; duration: 240; easing.type: Easing.OutBack }
        }
    }

    // 13. Mirror: turns around to show its back, pauses, and turns back.
    SequentialAnimation {
        id: mirrorAnim
        NumberAnimation { target: flip; property: "angle"; to: 180; duration: 420; easing.type: Easing.InOutCubic }
        PauseAnimation { duration: 200 }
        NumberAnimation { target: flip; property: "angle"; to: 0; duration: 420; easing.type: Easing.InOutCubic }
    }

    // 14. Show-off: a big leap while spinning all the way round.
    SequentialAnimation {
        id: leapAnim
        NumberAnimation { target: stretch; property: "yScale"; to: 0.86; duration: 130; easing.type: Easing.OutQuad }
        ParallelAnimation {
            NumberAnimation { target: stretch; property: "yScale"; to: 1.05; duration: 220 }
            NumberAnimation { target: shift; property: "y"; to: -logo.height * 0.28; duration: 380; easing.type: Easing.OutQuad }
            NumberAnimation { target: flip; property: "angle"; from: 0; to: 360; duration: 760; easing.type: Easing.InOutCubic }
        }
        ParallelAnimation {
            NumberAnimation { target: shift; property: "y"; to: 0; duration: 380; easing.type: Easing.OutBounce }
            NumberAnimation { target: stretch; property: "yScale"; to: 1; duration: 380 }
        }
        PropertyAction { target: flip; property: "angle"; value: 0 }
    }

    // 15. Waddle: rocks from foot to foot like a penguin, drifting a little each way.
    SequentialAnimation {
        id: waddleAnim
        ParallelAnimation {
            NumberAnimation { target: logo; property: "rotation"; to: 10; duration: 200; easing.type: Easing.InOutQuad }
            NumberAnimation { target: shift; property: "x"; to: logo.width * 0.03; duration: 200; easing.type: Easing.InOutQuad }
        }
        ParallelAnimation {
            NumberAnimation { target: logo; property: "rotation"; to: -10; duration: 360; easing.type: Easing.InOutQuad }
            NumberAnimation { target: shift; property: "x"; to: -logo.width * 0.03; duration: 360; easing.type: Easing.InOutQuad }
        }
        ParallelAnimation {
            NumberAnimation { target: logo; property: "rotation"; to: 10; duration: 360; easing.type: Easing.InOutQuad }
            NumberAnimation { target: shift; property: "x"; to: logo.width * 0.03; duration: 360; easing.type: Easing.InOutQuad }
        }
        ParallelAnimation {
            NumberAnimation { target: logo; property: "rotation"; to: 0; duration: 200; easing.type: Easing.InOutQuad }
            NumberAnimation { target: shift; property: "x"; to: 0; duration: 200; easing.type: Easing.InOutQuad }
        }
    }

    // Cool-down over: a quick pop of the robot and a halo behind it that grows and fades.
    ParallelAnimation {
        id: readyFlash
        SequentialAnimation {
            NumberAnimation { target: logo; property: "scale"; to: 1.09; duration: 140; easing.type: Easing.OutQuad }
            NumberAnimation { target: logo; property: "scale"; to: 1; duration: 320; easing.type: Easing.OutBack }
        }
        SequentialAnimation {
            PropertyAction { target: halo; property: "scale"; value: 0.7 }
            NumberAnimation { target: halo; property: "opacity"; to: 0.55; duration: 100 }
            ParallelAnimation {
                NumberAnimation { target: halo; property: "opacity"; to: 0; duration: 500; easing.type: Easing.OutQuad }
                NumberAnimation { target: halo; property: "scale"; to: 1.3; duration: 500; easing.type: Easing.OutQuad }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.bgApp
    }

    // One group, centred: equal flexible gaps above and below. When the window
    // is short the image (the only elastic piece) gives way first.
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: splash.margin
        spacing: splash.gap

        Item { Layout.fillHeight: true }

        // The wrapper takes the layout role; the animations move/rotate/scale it
        // with transforms only, so the layout never fights them.
        Item {
            id: logo
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: splash.imageSize
            Layout.maximumHeight: splash.imageSize
            Layout.minimumHeight: 40
            transformOrigin: Item.Bottom
            transform: [
                Scale { id: stretch; origin.x: logo.width / 2; origin.y: logo.height; xScale: 1; yScale: 1 },
                Rotation { id: flip; origin.x: logo.width / 2; origin.y: logo.height / 2
                           axis { x: 0; y: 1; z: 0 } angle: 0 },
                Translate { id: shift }
            ]

            Rectangle {   // halo of the "ready again" flash, behind the robot
                id: halo
                anchors.centerIn: parent
                width: Math.min(parent.width, parent.height) * 0.85
                height: width
                radius: width / 2
                color: Theme.accent
                opacity: 0
                scale: 0.7
            }

            Image {
                anchors.fill: parent
                source: Config.get("splash_image")
                sourceSize.width: 960   // keep it sharp (hi-dpi / fractional scaling)
                sourceSize.height: 960
                fillMode: Image.PreserveAspectFit
                horizontalAlignment: Image.AlignHCenter
                verticalAlignment: Image.AlignVCenter
                smooth: true
            }

            MouseArea {
                anchors.fill: parent
                // An arrow while the robot is busy or cooling down (clicks are ignored)
                cursorShape: splash.animBusy ? Qt.ArrowCursor : Qt.PointingHandCursor
                onClicked: splash.playLogo()
            }
        }

        Text {
            // The registered robot's name, or "ZOWI" when there is none.
            // Registered = both activeZowiName and activeZowiDeviceAddress are in the session
            // (loadActiveZowiName() would answer "Zowi" when unset, so read the raw value).
            readonly property string robotName: Session.loadActiveZowiDeviceAddress() !== ""
                ? Session.getString("activeZowiName", "") : ""
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: robotName !== "" ? robotName : splash.tr("zowi")
            color: splash.primary
            font.pixelSize: splash.titleSize
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 12
            font.bold: true
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: splash.tr("desktop")
            color: splash.primary
            font.pixelSize: splash.taglineSize
            opacity: 0.8
        }

        // Primary / secondary pills, exactly the WelcomeScreen ones.
        GridLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Math.round(splash.gap / 2)
            columns: splash.stackButtons ? 1 : 2
            columnSpacing: splash.gap
            rowSpacing: splash.gap

            HandButton {
                id: continueButton
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: splash.pillWidth
                Layout.preferredHeight: splash.pillHeight
                text: splash.tr("continue")

                contentItem: Text {
                    text: continueButton.text
                    font.pixelSize: Math.round(splash.pillHeight * 0.36)
                    font.bold: true
                    color: Theme.textInverse
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: height / 2
                    color: continueButton.pressed ? splash.accentPressed : splash.accent
                }
                onClicked: splash.splashFinished()
            }

            HandButton {
                id: quitButton
                visible: Config.get("button_quit_visible") === "true"
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: splash.pillWidth
                Layout.preferredHeight: splash.pillHeight
                text: splash.tr("quit")

                contentItem: Text {
                    text: quitButton.text
                    font.pixelSize: Math.round(splash.pillHeight * 0.30)
                    font.bold: true
                    color: splash.primary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    opacity: 0.8
                }
                background: Rectangle {
                    radius: height / 2
                    color: "transparent"
                    border.color: splash.primary
                    border.width: 2
                    opacity: 0.5
                }
                onClicked: splash.quitRequested()
            }
        }

        // Language pills: the selected one is highlighted.
        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: Math.round(splash.gap / 2)

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: splash.tr("select_language")
                color: splash.primary
                font.pixelSize: splash.chipFont
                opacity: 0.7
            }

            GridLayout {
                Layout.alignment: Qt.AlignHCenter
                columns: splash.wideChips ? 5 : 3
                columnSpacing: 8
                rowSpacing: 8

                Repeater {
                    model: splash.languages
                    delegate: HandButton {
                        id: chip
                        readonly property bool selected: splash.currentLocale === modelData.locale
                        Layout.preferredHeight: splash.chipHeight
                        Layout.preferredWidth: chipContent.implicitWidth + 2 * Math.round(splash.chipHeight * 0.5)
                        Layout.alignment: Qt.AlignHCenter
                        text: modelData.text

                        // Flag first, then the language name.
                        contentItem: Item {
                            implicitWidth: chipContent.implicitWidth
                            Row {
                                id: chipContent
                                anchors.centerIn: parent
                                spacing: Math.round(splash.chipHeight * 0.25)

                                FlagIcon {
                                    anchors.verticalCenter: parent.verticalCenter
                                    locale: modelData.locale
                                    width: Math.round(splash.chipHeight * 0.72)
                                    height: Math.round(width * 2 / 3)
                                    opacity: chip.selected ? 1.0 : 0.85
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: chip.text
                                    font.pixelSize: splash.chipFont
                                    font.bold: chip.selected
                                    color: splash.primary
                                    opacity: chip.selected ? 1.0 : 0.8
                                }
                            }
                        }
                        background: Rectangle {
                            radius: height / 2
                            color: chip.selected ? splash.hover : (chip.hovered ? Qt.lighter(splash.hover, 1.15) : "transparent")
                            border.color: splash.primary
                            border.width: chip.selected ? 2 : 1
                            opacity: chip.selected ? 0.9 : 0.5
                        }
                        onClicked: {
                            if (Translator.currentLocale() !== modelData.locale) {
                                Translator.load(modelData.locale)
                                Session.saveString("locale", modelData.locale)
                            }
                            splash.currentLocale = Translator.currentLocale()
                        }
                    }
                }
            }
        }

        // No-connection notice: inside the group (it never covers anything and
        // the group stays centred), same style as before.
        Rectangle {
            visible: splash.noticeVisible
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Math.min(520, splash.width - 2 * splash.margin)
            Layout.preferredHeight: noConnText.implicitHeight + 14
            radius: 12
            color: Theme.bgDisconnected
            border.color: Theme.warning
            border.width: 1

            Text {
                id: noConnText
                anchors.fill: parent
                anchors.margins: 7
                text: splash.tr("no_connection")
                color: Theme.textWarning
                font.pixelSize: splash.chipFont
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        Item { Layout.fillHeight: true }
    }

    Connections {
        target: Translator
        function onLanguageChanged() {
            splash.currentLocale = Translator.currentLocale()
            splash._rev++
        }
    }

    // Development overlay: reset the registered Zowi.
    Item {
        anchors.fill: parent
        z: 10
        visible: Config.devMode && Config.devOverlayVisible

        MessageBar {
            id: msgBar
            duration: parseInt(Config.get("message_duration")) || 2000
        }

        HandButton {
            id: resetButton
            anchors {
                left: parent.left
                bottom: msgBar.top
                margins: 12
            }
            implicitWidth: 90
            height: 32
            text: splash.tr("reset")

            contentItem: Text {
                text: parent.text
                color: Theme.textInverse
                font.pixelSize: 12
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: 16
                color: resetButton.pressed ? Theme.warningPressed : Theme.warning
            }

            enabled: !msgBar.visible

            onClicked: {
                if (msgBar.visible) return
                var addr = Session.loadActiveZowiDeviceAddress()
                if (!addr) addr = Robot.deviceAddress
                splash._resetNoZowi = (addr === "")
                // Forget the registered Zowi. The controller also tries a
                // factory rename (zowi_default_name) if it can reach the robot.
                forgetter.forget(addr)
            }
        }
    }

    ForgetController {
        id: forgetter
        onForgetFinished: function(unpaired, message) {
            if (splash._resetNoZowi)
                msgBar.show(splash.tr("reset_no_zowi"), Theme.error)
            else if (unpaired)
                msgBar.show(splash.tr("unpair_success"))
            else
                msgBar.show(splash.tr("unpair_app_only"))
        }
        onStatusMessage: function(text) { msgBar.show(text) }
    }

    Component.onCompleted: {
        splash.forceActiveFocus()
        if (animEnabled) startTimer.start()
    }
}
