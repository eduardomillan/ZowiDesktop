import QtQuick 2.15

// KeyActions: the keyboard -> robot command table shared by the Gamepad screen and
// the "control from any screen" driver (GlobalKeyControl). The key -> token map
// lives in the core (Commands.keyToken); this turns a token into the command.
QtObject {
    // Token of a key event, or "" when the key does nothing.
    function tokenFor(event) {
        switch (event.key) {
        case Qt.Key_Up:    return "up"
        case Qt.Key_Down:  return "down"
        case Qt.Key_Left:  return "left"
        case Qt.Key_Right: return "right"
        }
        return Commands.keyToken(event.text)
    }

    // { cmd, icon, nameKey, ach } for a token at `speed` (ms), or null. `nameKey` is the
    // PadScreen translation key of its name; `ach` is the
    // achievement that unlocks it, if any.
    function actionFor(token, speed) {
        switch (token) {
        case "up":        return { cmd: Commands.walkForward(speed), icon: "qrc:/images/android/pad_walk_forward.png", nameKey: "walk_forward" }
        case "down":      return { cmd: Commands.walkBackward(speed), icon: "qrc:/images/android/pad_walk_backward.png", nameKey: "walk_backward" }
        case "left":      return { cmd: Commands.moonwalkerLeft(speed, 30), icon: "qrc:/images/android/pad_moonwalker_left.png", nameKey: "moonwalker_left" }
        case "right":     return { cmd: Commands.moonwalkerRight(speed, 30), icon: "qrc:/images/android/pad_moonwalker_right.png", nameKey: "moonwalker_right" }
        case "turn_left": return { cmd: Commands.turnLeft(speed), icon: "qrc:/images/android/pad_turn_left_button.png", nameKey: "turn_left" }
        case "turn_right": return { cmd: Commands.turnRight(speed), icon: "qrc:/images/android/pad_turn_right_button.png", nameKey: "turn_right" }
        case "move_5":    return { cmd: Commands.updown(speed, 15), icon: "qrc:/images/android/pad_updown_button.png", nameKey: "updown" }
        case "move_8":    return { cmd: Commands.swing(speed, 15), icon: "qrc:/images/android/pad_swing_button.png", nameKey: "swing", ach: "swing" }
        case "move_9":    return { cmd: Commands.crusaitoForward(speed, 30), icon: "qrc:/images/android/pad_crusaito_button.png", nameKey: "crusaito", ach: "crusaito" }
        case "move_10":   return { cmd: Commands.crusaitoBackward(speed, 30), icon: "qrc:/images/android/pad_crusaito_button.png", nameKey: "crusaito", ach: "crusaito" }
        case "move_11":   return { cmd: Commands.jump(speed), icon: "qrc:/images/android/pad_jump_button.png", nameKey: "jump" }
        case "move_12":   return { cmd: Commands.flappingLeft(speed, 30), icon: "qrc:/images/android/pad_flapping_button.png", nameKey: "flapping", ach: "flapping" }
        case "move_13":   return { cmd: Commands.flappingRight(speed, 30), icon: "qrc:/images/android/pad_flapping_button.png", nameKey: "flapping", ach: "flapping" }
        case "move_14":   return { cmd: Commands.tiptoeSwing(speed, 15), icon: "qrc:/images/android/pad_tiptoe_swing_button.png", nameKey: "tiptoe_swing", ach: "tip_toe" }
        case "move_15":   return { cmd: Commands.bendForward(speed), icon: "qrc:/images/android/pad_bend_button.png", nameKey: "bend" }
        case "move_16":   return { cmd: Commands.bendBackward(speed), icon: "qrc:/images/android/pad_bend_button.png", nameKey: "bend" }
        case "move_17":   return { cmd: Commands.shakeLegLeft(speed), icon: "qrc:/images/android/pad_shake_leg_button.png", nameKey: "shake_leg", ach: "shake_leg" }
        case "move_18":   return { cmd: Commands.shakeLegRight(speed), icon: "qrc:/images/android/pad_shake_leg_button.png", nameKey: "shake_leg", ach: "shake_leg" }
        case "move_19":   return { cmd: Commands.jitter(speed, 15), icon: "qrc:/images/android/pad_jitter_button.png", nameKey: "jitter", ach: "jitter" }
        case "move_20":   return { cmd: Commands.ascendingTurn(speed, 15), icon: "qrc:/images/android/pad_ascending_turn_button.png", nameKey: "ascending_turn", ach: "ascending_turn" }
        }
        return null
    }

    // Icon of the speed notice.
    function speedIcon(speed) {
        return "qrc:/images/android/pad_speed_" + (speed === 2000 ? "slow" : (speed === 1000 ? "medium" : "fast")) + "_button.png"
    }

    // True when the achievements layer keeps this action locked.
    function isLocked(action) {
        return action.ach !== undefined && Achievements.locking
               && Achievements.unlockedIds.indexOf(action.ach) < 0
    }
}
