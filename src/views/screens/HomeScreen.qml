// HomeScreen: Main dashboard with two swipeable pages:
// Page 0 - Zowi Apps (games/modes), Page 1 - Projects.
import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

FocusScope {
    id: homeScope

    signal settingsClicked()
    signal achievementsClicked()
    signal gamepadClicked()
    signal zowiSaysClicked()
    signal timelineClicked()
    signal mouthsClicked()
    signal mouthEditorClicked()
    signal goSplash()
    signal goWelcome()
    signal projectRequested(string projectId)

    property string screenName: "HomeScreen"
    property real cellSpacing: 60
    property real iconSize: Math.min(home.width * 0.55, 90)
    property real headerFontSize: 26
    property real appsWidthPercent: 0.9
    property real appsHeightPercent: 1.0
    property real projectsWidthPercent: 0.9
    property real projectsHeightPercent: 1.0

    function tr(source) { return Translator.translate("HomeScreen.qml", source) }

    // Tooltip of a game tile: what it is, or why it cannot be opened yet.
    function gameTip(name, locked) {
        if (locked) return tr("tip_locked")
        if (name === tr("gamepad")) return tr("tip_gamepad")
        if (name === tr("timeline")) return tr("tip_timeline")
        if (name === tr("zowi_says")) return tr("tip_zowi_says")
        if (name === tr("mouths")) return tr("tip_mouths")
        if (name === tr("mouths_editor")) return home.robotReady ? tr("tip_mouths_editor") : tr("tip_need_robot")
        return ""
    }

    // Progressive unlock of the projects: each one needs the quiz of the previous
    // one (order of projects/index.json). Only while the achievements layer locks
    // content (same switch as the rest) and `projects_progressive_unlock` is on.
    function projectLocked(id) {
        return Achievements.locking
               && Config.get("projects_progressive_unlock") !== "false"
               && Projects.revision >= 0
               && Projects.blockingProjectId(id) !== ""
    }
    function projectName(id) {
        for (var i = 0; i < home.projectsData.length; ++i)
            if (home.projectsData[i].id === id) return home.projectsData[i].name
        return id
    }

    MessageBar {
        id: lockNotice
        parent: homeScope
        z: 100
    }

    Rectangle {
        id: home
        anchors.fill: parent
        property bool robotReady: Robot.connected && Robot.appId !== "" && Robot.battery >= 0

        color: Theme.bgApp

        property var projectsData: (function() {
            var info = [
                { id: "form", name: tr("robot_form"),      icon: "qrc:/images/android/robot_form_button.png",   enabled: true },
                { id: "gravity", name: tr("gravity"),         icon: "qrc:/images/android/gravity_button.png",      enabled: true },
                { id: "bio1", name: tr("robot_eyes"),      icon: "qrc:/images/android/eyes_button.png",         enabled: true },
                { id: "mouth", name: tr("mouth"),          icon: "qrc:/images/android/smile_button.png",      enabled: true },
                { id: "bio3", name: tr("robot_feet"),      icon: "qrc:/images/android/feet_button.png",         enabled: true },
                { id: "move", name: tr("move_objects"),    icon: "qrc:/images/android/move_button.png",        enabled: true },
                { id: "choreography", name: tr("choreography"),    icon: "qrc:/images/android/choreography_button.png", enabled: true },
                { id: "reprogram", name: tr("robot_alarm"),     icon: "qrc:/images/android/alarm_button.png",        enabled: true },
                { id: "adivinawi", name: tr("adivinawi"),       icon: "qrc:/images/android/adivinawi_button.png",    enabled: true },
                { id: "helloworld", name: tr("hello_world"),     icon: "qrc:/images/android/bitbloq_button.png",      enabled: true },
                { id: "bitbloq2", name: tr("bitbloq_sensors"), icon: "qrc:/images/android/bitbloq2_button.png",     enabled: true }
            ];
            // Tiles follow the order of projects/index.json (also the unlock order).
            var byId = {};
            for (var n = 0; n < info.length; ++n) byId[info[n].id] = info[n];
            var data = [];
            var ids = Projects.orderedIds();
            for (var k = 0; k < ids.length; ++k)
                if (byId[ids[k]]) data.push(byId[ids[k]]);
            return data;
        })()

    // Top bar with Settings (left); Ranking + Achievements sit on the right (below)
    Row {
        id: topBar
        anchors {
            top: statusIndicator.bottom
            left: parent.left
            right: parent.right
            margins: 15
        }
        height: 88

        HandButton {
            id: settingsBtn
            HoverTip { text: tr("tip_settings") }
            width: 88
            height: 88

            contentItem: Image {
                source: "qrc:/images/android/settings_button.png"
                sourceSize.width: 56
                sourceSize.height: 56
                fillMode: Image.PreserveAspectFit
            }

            background: Rectangle {
                radius: 44
                color: settingsBtn.pressed ? Theme.bgHover : "transparent"
            }

            onClicked: homeScope.settingsClicked()
        }
    }

    // Ranking + Achievements: same spot and shape as the games' corner buttons
    // (ScreenTemplate's corner slot: below the status bar, 12 px from the
    // right edge, spacing -10). The ranking art is a half pill (flat right
    // edge) and the achievements art a "D" (flat left edge), like ranking +
    // help in the games. Ranking is hidden when `ranking_enabled` is false. With the
    // achievements layer off (`achievements_enabled`) the Achievements button is
    // hidden and the ranking one switches to its round art.
    Row {
        id: rightButtons
        anchors {
            top: statusIndicator.bottom
            right: parent.right
            margins: 12
        }
        spacing: -10

        // Global ranking (same dialog as the games' corner button).
        HandButton {
            id: rankingBtn
            HoverTip { text: tr("tip_ranking") }
            width: 88
            height: 88
            visible: Ranking.enabled

            contentItem: Image {
                // Half pill when paired with the Achievements button, round when alone.
                source: Achievements.enabled ? "qrc:/images/android/ranking_button.png"
                                             : "qrc:/images/android/ranking_round_button.png"
                sourceSize.width: 56
                sourceSize.height: 56
                fillMode: Image.PreserveAspectFit
            }

            background: Rectangle {
                radius: 44
                color: rankingBtn.pressed ? Theme.bgHover : "transparent"
            }

            onClicked: rankingDialog.showList()
        }

        // Achievements collection (hidden when `achievements_enabled` is false).
        HandButton {
            id: achievementsBtn
            HoverTip { text: tr("tip_achievements") }
            width: 88
            height: 88
            visible: Achievements.enabled

            contentItem: Image {
                source: "qrc:/images/android/achievements_d_button.png"
                sourceSize.width: 56
                sourceSize.height: 56
                fillMode: Image.PreserveAspectFit
            }

            background: Rectangle {
                radius: 44
                color: achievementsBtn.pressed ? Theme.bgHover : "transparent"
            }

            onClicked: homeScope.achievementsClicked()
        }
    }

    // Connection status bar (top of the screen)
    StatusBar {
        id: statusIndicator
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            topMargin: 5
        }
    }

    // Page title and indicator
    Column {
        id: titleArea
        anchors {
            top: statusIndicator.bottom
            left: parent.left
            right: parent.right
            topMargin: 10
        }
        height: 50

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12

            Text {
                text: tr("zowi_apps")
                color: swipeView.currentIndex === 0 ? Theme.accent : Theme.primary
                font.pixelSize: headerFontSize
                font.bold: swipeView.currentIndex === 0
                opacity: swipeView.currentIndex === 0 ? 1.0 : 0.5

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: swipeView.currentIndex = 0
                }
            }

            Text {
                text: "|"
                color: Theme.primary
                font.pixelSize: headerFontSize
                opacity: 0.3
            }

            Text {
                text: tr("projects")
                color: swipeView.currentIndex === 1 ? Theme.accent : Theme.primary
                font.pixelSize: headerFontSize
                font.bold: swipeView.currentIndex === 1
                opacity: swipeView.currentIndex === 1 ? 1.0 : 0.5

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: swipeView.currentIndex = 1
                }
            }
        }
    }

    // SwipeView with 2 pages
    SwipeView {
        id: swipeView
        anchors {
            top: titleArea.bottom
            left: parent.left
            right: parent.right
            bottom: pageIndicator.top
            topMargin: 5
        }
        currentIndex: 0
        interactive: true

        // Page 0: Zowi Apps
        Item {
            ListModel { id: appsModel }

            Item {
                id: appsContainer
                anchors {
                    horizontalCenter: parent.horizontalCenter
                    verticalCenter: parent.verticalCenter
                }
                width: parent.width * homeScope.appsWidthPercent
                height: parent.height * homeScope.appsHeightPercent
                clip: true

                Row {
                    id: appsRow
                    anchors {
                        centerIn: parent
                        leftMargin: spacing * 2
                        rightMargin: spacing * 2
                    }
                    width: parent.width
                    spacing: 15

                    Repeater {
                        model: appsModel

                        delegate: Column {
                            spacing: 6
                            width: (appsRow.width - appsRow.spacing * (appsModel.count - 1)) / appsModel.count

                            readonly property real btnSize: Math.min(width * 0.55, 90)
                            // The Mouths Editor stays locked until its achievement is earned
                            // (only while the achievements layer locks content).
                            readonly property bool achievementLocked: model.name === tr("mouths_editor")
                                && Achievements.locking && Achievements.unlockedIds.indexOf("mouths_editor") < 0
                            // Grey-shade buttons that are not yet implemented (or locked).
                            readonly property bool isDisabled: !model.enabled || achievementLocked

                            Rectangle {
                                width: btnSize
                                height: btnSize
                                radius: Math.min(btnSize * 0.2, 16)
                                anchors.horizontalCenter: parent.horizontalCenter
                                color: isDisabled
                                       ? (Theme.bgDisabled)
                                       : (appMouse.containsMouse && home.robotReady ? Theme.bgHover : Theme.surface)
                                border.color: isDisabled
                                              ? (Theme.borderDisabled)
                                              : (Theme.accent)
                                border.width: 1
                                opacity: (!achievementLocked && (isDisabled || (name !== tr("mouths") && name !== tr("timeline") && name !== tr("zowi_says") && name !== tr("gamepad") && !home.robotReady))) ? Config.dimOpacity : 1.0

                                Image {
                                    anchors.centerIn: parent
                                    source: icon
                                    sourceSize.width: Math.min(btnSize * 0.6, 50)
                                    sourceSize.height: Math.min(btnSize * 0.6, 50)
                                    fillMode: Image.PreserveAspectFit
                                    opacity: achievementLocked ? 0.4 : (isDisabled ? 0.5 : 1.0)
                                }

                                LockBadge { visible: achievementLocked }

                                PressEffect { active: appMouse.pressed && appMouse.enabled }

                                MouseArea {
                                    id: appMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: (isDisabled || (name !== tr("mouths") && name !== tr("timeline") && name !== tr("zowi_says") && name !== tr("gamepad") && !home.robotReady)) ? Qt.ForbiddenCursor : Qt.PointingHandCursor
                                    // A locked tile still takes the click, to explain how to unlock it.
                                    enabled: achievementLocked || (!isDisabled && (name === tr("mouths") || name === tr("timeline") || name === tr("zowi_says") || name === tr("gamepad") ? true : home.robotReady))
                                    onClicked: {
                                        if (achievementLocked) {
                                            Achievements.showLockedHint("mouths_editor")
                                            return
                                        }
                                        if (name === tr("gamepad")) {
                                            homeScope.gamepadClicked()
                                        } else if (name === tr("zowi_says")) {
                                            homeScope.zowiSaysClicked()
                                        } else if (name === tr("timeline")) {
                                            homeScope.timelineClicked()
                                        } else if (name === tr("mouths")) {
                                            homeScope.mouthsClicked()
                                        } else if (name === tr("mouths_editor")) {
                                            homeScope.mouthEditorClicked()
                                        } else {
                                            console.log("Home: tapped", name)
                                        }
                                    }
                                }

                                // After the MouseArea: it must sit above it, or the
                                // hover never reaches the tooltip.
                                HoverTip { text: homeScope.gameTip(name, achievementLocked) }
                            }

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: name
                                color: isDisabled
                                       ? (Theme.fgDisabled)
                                       : (Theme.primary)
                                font.pixelSize: Math.min(parent.width * 0.1, 12)
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                opacity: !home.robotReady ? 0.6 : 1.0
                            }
                        }
                    }
                }
            }
        }

        // Page 1: Projects
        Item {

            Item {
                anchors {
                    horizontalCenter: parent.horizontalCenter
                    verticalCenter: parent.verticalCenter
                }
                width: parent.width * homeScope.projectsWidthPercent
                height: parent.height * homeScope.projectsHeightPercent
                clip: true

                // Always two rows, centred. The first row takes ceil(n/2) icons,
                // the second the rest (centred under it). Columns are equal
                // width (window width / icons in the first row) and the icon
                // size follows the column width (55 %, at most 90 px), so the
                // icons grow and shrink with the window, like the games row.
                Column {
                    id: projectsGrid
                    readonly property int columns: Math.max(1, Math.ceil(home.projectsData.length / 2))
                    readonly property real columnWidth: width / columns
                    readonly property real iconSize: Math.min(columnWidth * 0.55, 90)
                    anchors.centerIn: parent
                    width: parent.width
                    spacing: Math.min(homeScope.cellSpacing, iconSize * 0.5)

                    Repeater {
                        model: 2

                        Row {
                            id: projectsRow
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 0

                            Repeater {
                                model: index === 0
                                       ? home.projectsData.slice(0, projectsGrid.columns)
                                       : home.projectsData.slice(projectsGrid.columns)

                                Rectangle {
                                    id: projectCell
                                    width: projectsGrid.columnWidth
                                    height: projectsGrid.iconSize + 28
                                    color: "transparent"
                                    readonly property bool locked: homeScope.projectLocked(modelData.id)

                                    MouseArea {
                                        id: projectMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: (modelData.enabled && !projectCell.locked) ? Qt.PointingHandCursor : Qt.ForbiddenCursor
                                        enabled: modelData.enabled
                                        onClicked: {
                                            console.log("HomeScreen: project clicked, id:", modelData.id, "enabled:", modelData.enabled)
                                            if (projectCell.locked) {
                                                lockNotice.show(tr("project_locked").arg(
                                                    homeScope.projectName(Projects.blockingProjectId(modelData.id))))
                                                return
                                            }
                                            homeScope.projectRequested(modelData.id)
                                        }
                                    }

                                    // After the MouseArea, so the hover reaches it.
                                    HoverTip { text: projectCell.locked ? tr("tip_locked") : tr("tip_project").arg(modelData.name) }

                                    Column {
                                        anchors.centerIn: parent
                                        spacing: 4

                                        Rectangle {
                                            id: projectRect
                                            width: projectsGrid.iconSize
                                            height: projectsGrid.iconSize
                                            radius: Math.min(projectsGrid.iconSize * 0.2, 16)
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            color: (modelData.enabled && !projectCell.locked)
                                                   ? (projectMouse.containsMouse ? Theme.bgHover : Theme.surface)
                                                   : (Theme.bgDisabled)
                                            border.color: (modelData.enabled && !projectCell.locked)
                                                          ? (Theme.accent)
                                                          : (Theme.borderDisabled)
                                            border.width: 1
                                            opacity: modelData.enabled ? 1.0 : Config.dimOpacity

                                            Image {
                                                anchors.centerIn: parent
                                                width: projectsGrid.iconSize * 0.65
                                                height: projectsGrid.iconSize * 0.65
                                                source: modelData.icon
                                                sourceSize: Qt.size(projectsGrid.iconSize * 2, projectsGrid.iconSize * 2)
                                                fillMode: Image.PreserveAspectFit
                                                opacity: projectCell.locked ? 0.4 : (modelData.enabled ? 1.0 : 0.5)
                                            }

                                            LockBadge { visible: projectCell.locked }

                                            PressEffect { active: projectMouse.pressed }
                                        }

                                        Text {
                                            text: modelData.name
                                            color: modelData.enabled
                                                   ? (Theme.primary)
                                                   : (Theme.fgDisabled)
                                            font.pixelSize: Math.max(9, projectsGrid.iconSize * 0.16)
                                            horizontalAlignment: Text.AlignHCenter
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            width: Math.min(implicitWidth, projectsGrid.columnWidth - 4)
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Row {
        id: devNav
        visible: Config.devMode && Config.devOverlayVisible
        anchors.bottom: pageIndicator.top
        anchors.bottomMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 10

        HandButton {
            implicitWidth: 120
            height: 28
            text: "Splash"

            contentItem: Text {
                text: parent.text
                font.pixelSize: 10
                color: Theme.textInverse
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: 14
                color: Theme.warning
            }

            onClicked: homeScope.goSplash()
        }

        HandButton {
            implicitWidth: 120
            height: 28
            text: "Welcome"

            contentItem: Text {
                text: parent.text
                font.pixelSize: 10
                color: Theme.textInverse
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: 14
                color: Theme.warning
            }

            onClicked: homeScope.goWelcome()
        }
    }

    // Page indicator dots
    Row {
        id: pageIndicator
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 10

        Repeater {
            model: 2

            Rectangle {
                width: swipeView.currentIndex === index ? 12 : 8
                height: 8
                radius: 4
                color: swipeView.currentIndex === index ? Theme.accent : Theme.neutral

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: swipeView.currentIndex = index
                }
            }
        }
    }

    } // Rectangle

    Component.onCompleted: {
        // Auto-connect on launch (mirrors ZowiAppReborn's onResume ->
        // manageConnection). Registration binds the transport
        // (docs/project/TRANSPORT_HOWTO.md): reconnect over the registered
        // transport, not over whatever backend the startup probe happened to
        // pick (a Bluetooth-registered Zowi must not be pulled onto USB just
        // because the USB cable is plugged in).
        // With manual start-up (startup_connect off) the app waits in Standby
        // until the user presses Connect in the status bar.
        if (!Robot.connected && Robot.situation !== Robot.SituationTransportLost
                && Robot.situation !== Robot.SituationStandby) {
            var regTransport = Session.loadActiveZowiTransport()
            if (regTransport === "usb" && Robot.usbAvailable)
                Robot.connectUsb()
            else if ((regTransport === "bt" || regTransport === "bluetooth")
                     && Session.loadActiveZowiDeviceAddress() !== "")
                Robot.connectToDevice(Session.loadActiveZowiDeviceAddress())
            else if (Session.loadActiveZowiDeviceAddress() !== "")
                Robot.connectToDevice(Session.loadActiveZowiDeviceAddress())
            else if (Robot.activeTransport === Robot.TransportUsb && Robot.usbAvailable)
                Robot.connectUsb()
        }

        var apps = [
            { name: tr("gamepad"), icon: "qrc:/images/android/pad_button.png", enabled: true },
            { name: tr("timeline"), icon: "qrc:/images/android/timeline_button.png", enabled: true },
            { name: tr("zowi_says"), icon: "qrc:/images/android/simon_game_button.png", enabled: true },
            { name: tr("mouths"), icon: "qrc:/images/android/mouths_game_button.png", enabled: true },
            { name: tr("mouths_editor"), icon: "qrc:/images/android/mouths_editor_game_button.png", enabled: true }
        ]
        for (var i = 0; i < apps.length; i++)
            appsModel.append(apps[i])

        homeScope.forceActiveFocus()
    }

    RankingDialog {
        id: rankingDialog
    }
}
