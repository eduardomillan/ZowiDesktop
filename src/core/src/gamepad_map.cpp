#include <zowi/gamepad_map.h>

#include <cmath>

namespace zowi {

std::string gamepadTokenForButton(PadButton button)
{
    switch (button) {
    case PadButton::DpadUp:        return "up";          // walk forward
    case PadButton::DpadDown:      return "down";        // walk backward
    case PadButton::DpadLeft:      return "turn_left";
    case PadButton::DpadRight:     return "turn_right";
    case PadButton::LeftShoulder:  return "left";        // moonwalker left
    case PadButton::RightShoulder: return "right";       // moonwalker right
    case PadButton::A:             return "move_11";     // jump
    case PadButton::B:             return "move_5";      // up/down
    case PadButton::X:             return "move_15";     // bend
    case PadButton::Y:             return "move_8";      // swing (locked until its achievement)
    case PadButton::RightTrigger:  return "speed_up";
    case PadButton::LeftTrigger:   return "speed_down";
    case PadButton::Back:
    case PadButton::Guide:
    case PadButton::Start:
    case PadButton::LeftStick:
    case PadButton::RightStick:
        break;
    }
    return "";
}

namespace {

// Token of the stick direction along one axis, "" when that axis is not the one.
std::string tokenFor(float x, float y)
{
    if (std::fabs(y) >= std::fabs(x)) return y < 0 ? "up" : "down";
    return x < 0 ? "turn_left" : "turn_right";
}

// How far the stick is pushed towards the direction of `token`.
float pushTowards(const std::string &token, float x, float y)
{
    if (token == "up") return -y;
    if (token == "down") return y;
    if (token == "turn_left") return -x;
    if (token == "turn_right") return x;
    return 0.0f;
}

} // namespace

std::string StickDirection::update(float x, float y)
{
    // Keep the current direction while the stick is still pushed that way.
    if (!m_current.empty() && pushTowards(m_current, x, y) >= kReleaseAt)
        return m_current;
    if (std::fmax(std::fabs(x), std::fabs(y)) >= kPressAt)
        m_current = tokenFor(x, y);
    else
        m_current.clear();
    return m_current;
}

bool triggerPressed(float value, bool wasPressed)
{
    return wasPressed ? value >= StickDirection::kReleaseAt : value >= StickDirection::kPressAt;
}

} // namespace zowi
