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

    Rectangle {
        id: home
        anchors.fill: parent
        property bool robotReady: Robot.connected && Robot.appId !== "" && Robot.battery >= 0

        color: Config.get("color_bg_app") || "#f4f9f4"

        property var projectsData: (function() {
            var data = [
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
            console.log("HomeScreen: projectsData initialized, first item:", data[0].id, data[0].name, data[0].enabled);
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
                color: settingsBtn.pressed ? Config.get("color_bg_hover") || "#e0f0e0" : "transparent"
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
                color: rankingBtn.pressed ? Config.get("color_bg_hover") || "#e0f0e0" : "transparent"
            }

            onClicked: rankingDialog.showList()
        }

        // Achievements collection (hidden when `achievements_enabled` is false).
        HandButton {
            id: achievementsBtn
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
                color: achievementsBtn.pressed ? Config.get("color_bg_hover") || "#e0f0e0" : "transparent"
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
                color: swipeView.currentIndex === 0 ? Config.get("color_accent") || "#21a69b" : Config.get("color_primary") || "#2d5a2d"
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
                color: Config.get("color_primary") || "#2d5a2d"
                font.pixelSize: headerFontSize
                opacity: 0.3
            }

            Text {
                text: tr("projects")
                color: swipeView.currentIndex === 1 ? Config.get("color_accent") || "#21a69b" : Config.get("color_primary") || "#2d5a2d"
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
                                       ? (Config.get("color_bg_disabled") || "#e6e6e6")
                                       : (appMouse.containsMouse && home.robotReady ? Config.get("color_bg_hover") || "#e0f0e0" : "#ffffff")
                                border.color: isDisabled
                                              ? (Config.get("color_border_disabled") || "#c8c8c8")
                                              : (Config.get("color_accent") || "#21a69b")
                                border.width: 1
                                opacity: (isDisabled || (name !== tr("mouths") && name !== tr("timeline") && !home.robotReady)) ? 0.4 : 1.0

                                Image {
                                    anchors.centerIn: parent
                                    source: icon
                                    sourceSize.width: Math.min(btnSize * 0.6, 50)
                                    sourceSize.height: Math.min(btnSize * 0.6, 50)
                                    fillMode: Image.PreserveAspectFit
                                    opacity: isDisabled ? 0.5 : 1.0
                                }

                                MouseArea {
                                    id: appMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: (isDisabled || (name !== tr("mouths") && name !== tr("timeline") && !home.robotReady)) ? Qt.ForbiddenCursor : Qt.PointingHandCursor
                                    // A locked tile still takes the click, to explain how to unlock it.
                                    enabled: achievementLocked || (!isDisabled && (name === tr("mouths") || name === tr("timeline") ? true : home.robotReady))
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
                            }

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: name
                                color: isDisabled
                                       ? (Config.get("color_fg_disabled") || "#9e9e9e")
                                       : (Config.get("color_primary") || "#2d5a2d")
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
                                    width: projectsGrid.columnWidth
                                    height: projectsGrid.iconSize + 28
                                    color: "transparent"

                                    MouseArea {
                                        id: projectMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: modelData.enabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
                                        enabled: modelData.enabled
                                        onClicked: {
                                            console.log("HomeScreen: project clicked, id:", modelData.id, "enabled:", modelData.enabled)
                                            homeScope.projectRequested(modelData.id)
                                        }
                                    }

                                    Column {
                                        anchors.centerIn: parent
                                        spacing: 4

                                        Rectangle {
                                            id: projectRect
                                            width: projectsGrid.iconSize
                                            height: projectsGrid.iconSize
                                            radius: Math.min(projectsGrid.iconSize * 0.2, 16)
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            color: modelData.enabled
                                                   ? (projectMouse.containsMouse ? Config.get("color_bg_hover") || "#e0f0e0" : "#ffffff")
                                                   : (Config.get("color_bg_disabled") || "#e6e6e6")
                                            border.color: modelData.enabled
                                                          ? (Config.get("color_accent") || "#21a69b")
                                                          : (Config.get("color_border_disabled") || "#c8c8c8")
                                            border.width: 1
                                            opacity: modelData.enabled ? 1.0 : 0.4

                                            Image {
                                                anchors.centerIn: parent
                                                width: projectsGrid.iconSize * 0.65
                                                height: projectsGrid.iconSize * 0.65
                                                source: modelData.icon
                                                sourceSize: Qt.size(projectsGrid.iconSize * 2, projectsGrid.iconSize * 2)
                                                fillMode: Image.PreserveAspectFit
                                                opacity: modelData.enabled ? 1.0 : 0.5
                                            }
                                        }

                                        Text {
                                            text: modelData.name
                                            color: modelData.enabled
                                                   ? (Config.get("color_primary") || "#2d5a2d")
                                                   : (Config.get("color_fg_disabled") || "#9e9e9e")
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
                color: "#ffffff"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: 14
                color: Config.get("color_warning") || "#e67e22"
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
                color: "#ffffff"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                radius: 14
                color: Config.get("color_warning") || "#e67e22"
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
                color: swipeView.currentIndex === index ? Config.get("color_accent") || "#21a69b" : "#cccccc"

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
        if (!Robot.connected && Robot.situation !== Robot.SituationTransportLost) {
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
