import QtQuick 2.15

// Uniform "pressed" feedback for a button or tile: while `active` the parent
// shrinks a little and (optionally) a soft shade covers it. Declare it as a
// child of the thing that is pressed:
//
//   Rectangle { ...  PressEffect { active: mouse.pressed } }
//
// The shade follows the parent's `radius` (or `cornerRadius` when the parent has
// none, e.g. a Button: HandButton passes its background's). Turn the shade off
// (`shade: false`) for parents that are an Image: a square would show over the
// transparent corners. The look is set by `press_effect_scale` (size while
// pressed, 1 = no change) and `press_effect_shade` (0 = no shade). The scale is applied to the parent with a Binding, so the
// parent must not set its own `scale`.
Item {
    id: fx

    property bool active: false
    property bool shade: true
    // Both come from config.json (`press_effect_scale`, `press_effect_shade`) and
    // can be overridden per instance.
    function _num(key, fallback, lo, hi) {
        var v = parseFloat(Config.get(key))
        return isNaN(v) ? fallback : Math.max(lo, Math.min(hi, v))
    }
    property real pressedScale: _num("press_effect_scale", 0.95, 0.5, 1.0)
    property real shadeOpacity: _num("press_effect_shade", 0.12, 0.0, 1.0)
    property real cornerRadius: (parent && parent.radius !== undefined) ? parent.radius : 0

    anchors.fill: parent
    z: 100

    property real _scale: active ? pressedScale : 1.0
    Behavior on _scale { NumberAnimation { duration: 80 } }
    Binding { target: fx.parent; property: "scale"; value: fx._scale }

    Rectangle {
        anchors.fill: parent
        visible: fx.shade
        radius: fx.cornerRadius
        color: Theme.scrim
        opacity: fx.active ? fx.shadeOpacity : 0.0
        Behavior on opacity { NumberAnimation { duration: 80 } }
    }
}
