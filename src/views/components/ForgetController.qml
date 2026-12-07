// ForgetController: shared, non-visual helper that "forgets" the registered
// Zowi. As part of forgetting it attempts to leave the robot without a name
// ("#", the firmware's "not baptized" name) by connecting if needed, sending
// the "R #\r" command, and waiting for the firmware ACK (&&F). The rename
// is best-effort: if the robot can't be reached or does not ACK, forgetting
// still completes (the device is unpaired and the session is cleared).
import QtQuick 2.15

Item {
    id: forgetter

    signal forgetFinished(bool unpaired, string message)
    signal statusMessage(string text)

    // "#" = robot without a name (not baptized); the rename screen shows it as "Zowi".
    readonly property string defaultName: "#"

    // Internal state.
    property string _address: ""
    property bool _active: false
    property bool _waitingAck: false
    property bool _initiatedConnect: false

    function tr(source) { return Translator.translate("ForgetController.qml", source) }

    function forget(address) {
        if (_active) return
        _active = true
        _address = address || ""
        if (_address === "") {
            // Nothing registered: just drop any stale app data.
            finalize(true, "")
            return
        }
        statusMessage(tr("renaming"))
        if (Robot.connected) {
            // Skip rename if the robot already has no name.
            if (Robot.deviceName && Robot.deviceName === defaultName) {
                doUnpair()
                return
            }
            sendRename()
        } else {
            // Try to connect (transport-aware) so we can issue the rename.
            _initiatedConnect = true
            connectTimer.restart()
            var transport = Session.loadActiveZowiTransport()
            if (transport === "usb")
                Robot.connectUsb()
            else
                Robot.connectToDevice(_address)
        }
    }

    function sendRename() {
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
        doUnpair()
    }

    function doUnpair() {
        if (Robot.connected) Robot.disconnectFromDevice()
        Robot.unpairDevice(_address)
    }

    function finalize(unpaired, message) {
        Session.clearActive()
        Session.saveWizardDismissed(false)
        Robot.setTransportPreference(Robot.TransportAuto)
        _active = false
        _initiatedConnect = false
        _waitingAck = false
        connectTimer.stop()
        ackTimer.stop()
        forgetFinished(unpaired, message)
    }

    Timer {
        id: connectTimer
        interval: 3000
        onTriggered: {
            if (!_active || _waitingAck) return
            // Could not reach the robot in time: forget anyway (best effort).
            _initiatedConnect = false
            doUnpair()
        }
    }

    Timer {
        id: ackTimer
        interval: 3000
        onTriggered: {
            if (!_waitingAck) return
            // Robot did not ACK the rename: forget anyway.
            _waitingAck = false
            // rename_skipped has no placeholder in any locale, so no .arg().
            statusMessage(tr("rename_skipped"))
            doUnpair()
        }
    }

    Connections {
        target: Robot
        function onConnectedChanged() {
            if (!_active || _waitingAck) return
            if (Robot.connected && _initiatedConnect) {
                _initiatedConnect = false
                connectTimer.stop()
                if (Robot.deviceName && Robot.deviceName === defaultName) {
                    doUnpair()
                    return
                }
                sendRename()
            }
        }
        // Parsed final ack (&&F). Not a search in the raw chunks: Bluetooth may
        // split the frame ("&" then "&F%%") and the ack would be missed.
        function onFinalAckReceived() {
            if (_waitingAck)
                onRenameAcked()
        }
        function onUnpairFinished(success, message) {
            if (!_active) return
            // The registered Zowi is gone: finalize and fall back to Automatic.
            finalize(success, message)
        }
    }
}
