import QtQuick 2.15

// KeyEffect: the button of the key just pressed appears in the middle of the window,
// grows up to `keyboard_effect_size` of the window (default 50 %), looks pressed (the
// pressed image of the button, a little smaller) and fades away. Its transparency
// is `keyboard_effect_opacity`.
// It never takes clicks. Call play("qrc:/...png").
Item {
    id: root
    anchors.fill: parent
    z: 90
    enabled: false

    readonly property real fraction: {
        var v = parseFloat(Config.get("keyboard_effect_size"))
        return isNaN(v) ? 0.5 : Math.max(0.1, Math.min(1.0, v))
    }

    readonly property real maxOpacity: {
        var v = parseFloat(Config.get("keyboard_effect_opacity"))
        return isNaN(v) ? 0.7 : Math.max(0.1, Math.min(1.0, v))
    }
    property string _normal: ""
    property string _pressed: ""

    function play(source) {
        if (!source) return
        _normal = source
        // The speed buttons have no pressed image: they only shrink.
        _pressed = source.indexOf("pad_speed_") >= 0 ? source : source.replace("/pad_", "/pressed_pad_")
        icon.source = _normal
        anim.restart()
    }

    Image {
        id: icon
        anchors.centerIn: parent
        width: Math.min(root.width, root.height) * root.fraction
        height: width
        sourceSize: Qt.size(512, 512)
        fillMode: Image.PreserveAspectFit
        opacity: 0
        scale: 0.2
    }

    SequentialAnimation {
        id: anim
        PropertyAction { target: icon; property: "scale"; value: 0.2 }
        PropertyAction { target: icon; property: "opacity"; value: 0 }
        ParallelAnimation {
            NumberAnimation { target: icon; property: "scale"; to: 1.0; duration: 260; easing.type: Easing.OutBack }
            NumberAnimation { target: icon; property: "opacity"; to: root.maxOpacity; duration: 200 }
        }
        // Pressed: the pressed image and a small shrink, like a real button.
        ScriptAction { script: icon.source = root._pressed }
        NumberAnimation { target: icon; property: "scale"; to: 0.9; duration: 90 }
        PauseAnimation { duration: 140 }
        ParallelAnimation {
            NumberAnimation { target: icon; property: "opacity"; to: 0; duration: 280 }
            NumberAnimation { target: icon; property: "scale"; to: 1.15; duration: 280 }
        }
    }
}
