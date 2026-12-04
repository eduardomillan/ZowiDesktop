import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

// Generic project screen: shared layout for all learning projects. Parametrised
// by projectId; content (page HTML, quiz, strings) is loaded per project from
// the Projects controller. Subclassing ScreenTemplate keeps the visual shell
// (status bar, header, back/right buttons, footer) identical across projects.
ScreenTemplate {
    id: projectScreen
    screenName: "ProjectScreen"
    showBackButton: true
    showRightButton: true
    rightButtonSource: doneIconSource
    contentTopMargin: 50
    // The star is read-only until the project quiz is passed; once on, turning
    // it off asks for confirmation (it clears the completed status).
    rightButtonEnabled: completed
    rightButtonToolTip: tr("star_locked_tooltip")
    onRightClicked: if (completed) resetConfirm.active = true

    property string projectId: ""
    title: project.title || tr("title")
    subtitle: ""
    property int buttonHeight: 56  // Configurable button height
    // Share of the window width taken by the explanatory text (and its image),
    // centred; the rest is left as side margin. Lower it for narrower text.
    property real articleWidthRatio: 0.85

    // Emitted when the (optional) third footer button is pressed. `target` is
    // the project's configured action_target (e.g. "gamepad"); main.qml maps
    // it to a concrete screen (pop to Home first, then push the destination).
    signal actionRequested(string target)

    // Firmware-install state (projects carrying a hex_path). The install runs
    // through Robot.restoreFirmware (STK500v1), which reports progress and
    // outcome via the restore signals connected below.
    property bool installing: false
    property int installProgress: 0
    property bool installBatteryLow: false

    function tr(source) { return Translator.translate("ProjectScreen.qml", source) }
    // Firmware-install texts: the project's own (strings/<locale>.json), so each
    // project names its firmware (Alarm, Adivinawi…); generic fallback otherwise.
    function fwText(key) {
        var t = project.firmwareTexts ? project.firmwareTexts[key] : ""
        return t ? t : tr(key)
    }

    // Format milliseconds to mm:ss
    function formatCountdown(ms) {
        if (ms <= 0) return ""
        var totalSeconds = Math.floor(ms / 1000)
        var minutes = Math.floor(totalSeconds / 60)
        var seconds = totalSeconds % 60
        return (minutes < 10 ? "0" + minutes : minutes) + ":" + (seconds < 10 ? "0" + seconds : seconds)
    }

    // Project data from Projects controller
    readonly property var project: Projects.getProject(projectId)
    property bool completed: false
    property bool quizStarted: false
    property string contentHtml: ""
    property real thumbHeight: 120
    footerHeight: 0

    property string doneIconSource: completed
        ? "qrc:/images/android/project_done_icon.png"
        : "qrc:/images/android/project_not_done_outline_icon.png"

    function refreshCompleted() { completed = Projects.isCompleted(projectId) }

    function loadContentHtml() {
        contentHtml = Projects.loadHtml(projectId, Translator.currentLocale())
    }

    Component.onCompleted: {
        refreshCompleted()
        loadContentHtml()
    }
    Connections {
        target: Projects
        function onProjectsChanged() { projectScreen.refreshCompleted() }
    }
    Connections {
        target: Translator
        function onLanguageChanged() { projectScreen.loadContentHtml() }
    }
    // Firmware restore progress/outcome (Phase 2/3), same pattern as Settings:
    // the install state is local, the overlay renders progress + battery dialog.
    Connections {
        target: Robot
        function onFirmwareRestoreStarted() {
            if (!projectScreen.installing) return
            installProgress = 0
        }
        function onFirmwareRestoreProgress(percent, written, total) {
            if (!projectScreen.installing) return
            installProgress = percent
        }
        function onFirmwareRestoreFinished(success, message) {
            if (!projectScreen.installing) return
            projectScreen.installing = false
            installBatteryLow = false
            installProgress = success ? 100 : 0
            if (success) {
                msgBar.show(fwText("firmware_success"))
                Achievements.firmwareInstalled()
            } else
                msgBar.show(tr("firmware_failed"), Config.get("color_error") || "#c0392b")
        }
        function onFirmwareRestoreBatteryLow(level) {
            if (!projectScreen.installing) return
            installBatteryLow = true
        }
    }

    function startInstall(batteryAcknowledged) {
        projectScreen.installing = true
        installProgress = 0
        msgBar.show(fwText("firmware_started"))
        Robot.restoreFirmware(project.firmwarePath, batteryAcknowledged)
    }

    function openLink() {
        Qt.openUrlExternally(project.url || tr("url"))
    }

    // Quiz finished handler
    function onQuizFinished(allCorrect) {
        quizStarted = false
        if (allCorrect) {
            Projects.setCompleted(projectId)
            // Passing the quiz awards the project's achievement (no-op when the
            // layer is off or the project has none).
            Achievements.projectCompleted(project.achievementId || "")
            msgBar.show(tr("quiz_passed"), Config.get("color_primary") || "#2d5a2d")
        } else {
            var remaining = Projects.getBlockadeRemainingMs(projectId)
            msgBar.show(tr("quiz_failed").arg(formatCountdown(remaining)), Config.get("color_warning") || "#e67e22")
        }
    }

    // Quiz blocked handler
    function onQuizBlocked(remainingMs) {
        msgBar.show(tr("quiz_blocked").arg(formatCountdown(remainingMs)), Config.get("color_warning") || "#e67e22")
    }

    Item {
        id: contentPanel
        anchors.fill: parent
        visible: !projectScreen.quizStarted

        // Parametrizable vertical gap between the article Flickable and the
        // buttons row below it.
        property real buttonsTopGap: 0

        Flickable {
            id: articleFlick
            anchors {
                top: parent.top
                left: parent.left
                right: parent.right
                bottom: buttonsRow.top
                bottomMargin: contentPanel.buttonsTopGap
            }
            clip: true
            contentWidth: width
            contentHeight: articleCol.height
            boundsBehavior: Flickable.StopAtBounds

            Rectangle {
                visible: projectScreen.debugBorders
                anchors.fill: articleCol
                border.color: "lightgray"
                border.width: 1
                color: "transparent"
                radius: 4
                z: 1000
            }

            Column {
                id: articleCol
                width: articleFlick.width * projectScreen.articleWidthRatio
                x: (articleFlick.width - width) / 2
                spacing: 20

                Image {
                    id: projectThumb
                    source: project && project.image ? project.image : ""
                    width: parent.width
                    height: projectScreen.thumbHeight
                    anchors.horizontalCenter: parent.horizontalCenter
                    fillMode: Image.PreserveAspectFit
                }

                Text {
                    id: articleText
                    width: parent.width
                    text: projectScreen.contentHtml
                    textFormat: Text.RichText
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    color: Config.get("color_primary") || "#2d5a2d"
                    font.pixelSize: 16
                    onLinkActivated: Qt.openUrlExternally(link)
                }
            }
        }

        // Action buttons: always visible below the scrollable article, separated
        // by a parametrizable vertical gap (contentPanel.buttonsTopGap).
        Row {
            id: buttonsRow
            anchors {
                horizontalCenter: parent.horizontalCenter
                bottom: parent.bottom
                bottomMargin: 16
            }
            spacing: 15

            HandButton {
                id: learnMoreButton
                implicitWidth: 200
                height: projectScreen.buttonHeight
                text: projectScreen.tr("learn_more")
                background: Rectangle {
                    color: learnMoreButton.pressed ? Config.get("color_accent_pressed") || "#17736c" : Config.get("color_accent") || "#21a69b"
                    radius: 28
                }
                contentItem: Text {
                    text: parent.text
                    color: "#ffffff"
                    font.pixelSize: 16
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: openLink()
            }

            HandButton {
                id: testButton
                implicitWidth: 200
                height: projectScreen.buttonHeight
                text: projectScreen.tr("test")
                enabled: !projectScreen.quizStarted && Projects.isQuizEnabled()
                background: Rectangle {
                    color: testButton.pressed ? Config.get("color_warning_pressed") || "#d35400" : Config.get("color_warning") || "#e67e22"
                    radius: 28
                    opacity: testButton.enabled ? 1 : 0.5
                }
                contentItem: Text {
                    text: parent.text
                    color: "#ffffff"
                    font.pixelSize: 16
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (quizComponent.isBlocked) {
                        onQuizBlocked(quizComponent.blockadeRemainingMs)
                        return
                    }
                    projectScreen.quizStarted = true
                    quizComponent.startQuiz()
                }
            }

            // Optional third button: shown only when the project configures an
            // action_target (project.json); label comes from the project's
            // strings/<locale>.json ("action_label"). Routes through main.qml.
            HandButton {
                id: actionButton
                visible: project.actionTarget && project.actionTarget !== ""
                implicitWidth: 200
                height: projectScreen.buttonHeight
                text: project.actionLabel || project.actionTarget || ""
                background: Rectangle {
                    color: actionButton.pressed ? Config.get("color_primary_pressed") || "#1f4a1f" : Config.get("color_primary") || "#2d5a2d"
                    radius: 28
                }
                contentItem: Text {
                    text: parent.text
                    color: "#ffffff"
                    font.pixelSize: 16
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: projectScreen.actionRequested(project.actionTarget)
            }

            // Firmware-install button: shown only for projects carrying a hex
            // (Reprogram → Alarm). Conn-gated like Settings' restore; disabled
            // while the robot is already flashing. Flashes from this window
            // (decision 3 in docs/project), not via main.qml navigation.
            HandButton {
                id: installButton
                visible: project.hexPath && project.hexPath !== ""
                implicitWidth: 200
                height: projectScreen.buttonHeight
                text: projectScreen.fwText("install_firmware")
                enabled: Robot.connected && !projectScreen.installing && !projectScreen.quizStarted
                background: Rectangle {
                    color: installButton.pressed ? Config.get("color_primary_pressed") || "#1f4a1f" : Config.get("color_primary") || "#2d5a2d"
                    radius: 28
                    opacity: installButton.enabled ? 1 : 0.5
                }
                contentItem: Text {
                    text: parent.text
                    color: "#ffffff"
                    font.pixelSize: 16
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    installConfirm.lowBattery = Robot.batteryLow
                    installConfirm.active = true
                }
            }
        }
    }

    QuizComponent {
        id: quizComponent
        anchors.fill: parent
        visible: projectScreen.quizStarted
        projectId: projectScreen.projectId
        questions: project.questions
        onFinished: onQuizFinished(allCorrect)
        onBlocked: onQuizBlocked(remainingMs)
    }

    MessageBar {
        id: msgBar
    }

    FirmwareInstallOverlay {
        id: installOverlay
        anchors.fill: parent
        active: projectScreen.installing
        progress: installProgress
        batteryLow: installBatteryLow
        progressText: fwText("firmware_progress")
        titleText: tr("firmware_battery_low")
        confirmText: tr("confirm")
        cancelText: tr("cancel")
    }

    // Asks once before flashing; when the battery is already known to be low the
    // same dialog warns about it and the install does not ask again.
    ConfirmOverlay {
        id: installConfirm
        parent: projectScreen
        anchors.fill: parent
        property bool lowBattery: false
        titleText: lowBattery ? tr("install_confirm_low_battery").arg(Robot.lowBatteryThreshold)
                              : tr("install_confirm")
        confirmText: tr("confirm")
        cancelText: tr("cancel")
        onConfirmed: projectScreen.startInstall(lowBattery)
    }

    ConfirmOverlay {
        id: resetConfirm
        // Whole screen (not just the content area), so the star and the back
        // button are covered by the scrim too.
        parent: projectScreen
        anchors.fill: parent
        titleText: tr("reset_completed_confirm")
        confirmText: tr("confirm")
        cancelText: tr("cancel")
        onConfirmed: Projects.setCompleted(projectId, false)
    }
}
