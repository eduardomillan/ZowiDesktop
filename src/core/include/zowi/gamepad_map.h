#pragma once

#include <string>

namespace zowi {

// Game controller map: which robot action each button of a real game controller
// fires. It uses the same tokens as the keyboard (see key_map.h), so the GUI turns
// both into commands with one table (KeyActions.qml). The controller is read in the
// GUI (SDL2); this file only holds the meaning, so it can be tested without a pad.
//
// Buttons follow the usual "Xbox" layout; SDL maps PlayStation, Switch and
// generic pads to it (A = bottom face button, B = right, X = left, Y = top).
enum class PadButton {
    A, B, X, Y,
    Back, Guide, Start,
    LeftStick, RightStick,
    LeftShoulder, RightShoulder,
    DpadUp, DpadDown, DpadLeft, DpadRight,
    LeftTrigger, RightTrigger,
};

// Token of a button: D-pad up/down walk, left/right turn; shoulders moonwalk;
// A jump, B up/down, X bend, Y swing; triggers change the speed. "" for the
// buttons that do nothing (Back, Guide, Start, stick clicks).
std::string gamepadTokenForButton(PadButton button);

// The left stick works like the D-pad. Axes go from -1 to 1 (up is negative y,
// as SDL reports it). A direction starts when the stick goes past `kPressAt` on
// its main axis and lasts until it comes back under `kReleaseAt` (hysteresis, so a
// stick held near the edge does not flicker between moving and stopping).
class StickDirection {
public:
    static constexpr float kPressAt = 0.5f;
    static constexpr float kReleaseAt = 0.3f;

    // Feeds the current position; returns the token now in effect
    // ("up", "down", "turn_left", "turn_right" or "" when centred).
    std::string update(float x, float y);
    const std::string &current() const { return m_current; }
    void reset() { m_current.clear(); }

private:
    std::string m_current;
};

// Analog triggers act as buttons: pressed past kPressAt, released under kReleaseAt.
// Returns the new pressed state from the value (0..1) and the previous state.
bool triggerPressed(float value, bool wasPressed);

} // namespace zowi
