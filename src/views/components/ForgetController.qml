// ForgetController: shared, non-visual helper that "forgets" the registered
// Zowi (the one saved in the session). Steps (TB21):
//   1. Rename: only when the registered Zowi is the robot connected and
//      identified right now (Robot.shouldRenameOnForget, rule in core), send
//      "R #\r" (the firmware's "not baptized" name, shown as "Zowi") and wait
//      for its final ACK (&&F) with the identity polling paused. Best effort:
//      no ACK in time, forget anyway. It never opens a link only to rename.
//   2. Always cut the link (Robot.disconnectFromDevice), connected or not, so
//      no connect attempt or Bluetooth reconnect loop goes on with the
//      forgotten robot and the app stops remembering its address or port.
//   3. Bluetooth: ask the computer to unpair it. USB: nothing to unpair.
//   4. Clear the session and report the result (resultText / resultIsError).
import QtQuick 2.15

Item {
    id: forgetter

    // Emitted once forgetting is over. unpaired: the computer's Bluetooth no
    // longer remembers the robot (true for USB and when nothing was registered).
    signal forgetFinished(bool unpaired, string message)
    signal statusMessage(string text)

    // Text for the message bar once forgetFinished is emitted, already translated.
    property string resultText: ""
    property bool resultIsError: false

    // "#" = robot without a name (not baptized); the rename screen shows it as "Zowi".
    readonly property string defaultName: "#"

    // Internal state.
    property string _address: ""
    property bool _usb: false
    property bool _active: false
    property bool _waitingAck: false
    property bool _waitingUnpair: false
    property bool _pollingPaused: false

    function tr(source) { return Translator.translate("ForgetController.qml", source) }

    // Forgets the Zowi registered in the session (address/port and transport).
    function forget() {
        if (_active) return
        _active = true
        _address = Session.loadActiveZowiDeviceAddress() || ""
        _usb = (Session.loadActiveZowiTransport() === "usb")
        if (_address === "") {
            // Nothing registered: drop any stale app data, touch no robot.
            finish(true, "", tr("reset_no_zowi"), true)
            return
        }
        if (Robot.shouldRenameOnForget(_address)) {
            statusMessage(tr("renaming"))
            sendRename()
        } else {
            unpair()
        }
    }

    function sendRename() {
        // The identity polling would answer with its own &&F, which could be
        // taken for the rename's ACK: pause it while waiting.
        Robot.setDataPollingEnabled(false)
        _pollingPaused = true
        _waitingAck = true
        ackTimer.restart()
        Robot.sendData("R " + defaultName + "\r")
    }

    function onRenameAcked() {
        if (!_waitingAck) return
        _waitingAck = false
        ackTimer.stop()
        Robot.setDeviceName(defaultName)
        statusMessage(tr("renamed"))
        unpair()
    }

    function resumePolling() {
        if (!_pollingPaused) return
        _pollingPaused = false
        Robot.setDataPollingEnabled(true)
    }

    function unpair() {
        _waitingAck = false
        ackTimer.stop()
        resumePolling()
        // Always: stops a connect attempt or a reconnect loop still running.
        Robot.disconnectFromDevice()
        if (_usb) {
            // A USB cable has nothing to unpair.
            finish(true, "", tr("forget_done"), false)
            return
        }
        _waitingUnpair = true
        unpairTimer.restart()
        Robot.unpairDevice(_address)
    }

    function finish(unpaired, message, text, isError) {
        Session.clearActive()
        Session.saveWizardDismissed(false)
        Robot.setTransportPreference(Robot.TransportAuto)
        _active = false
        _waitingAck = false
        _waitingUnpair = false
        ackTimer.stop()
        unpairTimer.stop()
        resumePolling()
        resultText = text
        resultIsError = isError
        forgetFinished(unpaired, message)
    }

    function finishUnpair(success, message) {
        finish(success, message, success ? tr("unpair_success") : tr("unpair_app_only"), false)
    }

    Timer {
        id: ackTimer
        interval: 3000
        onTriggered: {
            if (!_waitingAck) return
            // The robot did not ACK the rename: forget anyway.
            // rename_skipped has no placeholder in any locale, so no .arg().
            statusMessage(tr("rename_skipped"))
            unpair()
        }
    }

    Timer {
        // The computer's Bluetooth did not answer the unpair: the app forgets
        // the robot anyway, and says the computer may still remember it.
        id: unpairTimer
        interval: 8000
        onTriggered: {
            if (_active && _waitingUnpair)
                finishUnpair(false, "")
        }
    }

    Connections {
        target: Robot
        function onConnectedChanged() {
            // The link dropped while waiting for the rename's ACK: go on.
            if (_active && _waitingAck && !Robot.connected)
                unpair()
        }
        // Parsed final ack (&&F). Not a search in the raw chunks: Bluetooth may
        // split the frame ("&" then "&F%%") and the ack would be missed.
        function onFinalAckReceived() {
            if (_waitingAck)
                onRenameAcked()
        }
        function onUnpairFinished(success, message) {
            if (!_active || !_waitingUnpair) return
            finishUnpair(success, message)
        }
    }
}
