#include <zowi/gamepad_map.h>
#include <zowi/key_map.h>
#include <cassert>
#include <iostream>

using zowi::PadButton;

void test_buttons() {
    std::cout << "test_buttons: " << std::flush;
    assert(zowi::gamepadTokenForButton(PadButton::DpadUp) == "up");
    assert(zowi::gamepadTokenForButton(PadButton::DpadDown) == "down");
    assert(zowi::gamepadTokenForButton(PadButton::DpadLeft) == "turn_left");
    assert(zowi::gamepadTokenForButton(PadButton::DpadRight) == "turn_right");
    assert(zowi::gamepadTokenForButton(PadButton::LeftShoulder) == "left");
    assert(zowi::gamepadTokenForButton(PadButton::RightShoulder) == "right");
    assert(zowi::gamepadTokenForButton(PadButton::A) == "move_11");
    assert(zowi::gamepadTokenForButton(PadButton::B) == "move_5");
    assert(zowi::gamepadTokenForButton(PadButton::X) == "move_15");
    assert(zowi::gamepadTokenForButton(PadButton::Y) == "move_8");
    assert(zowi::gamepadTokenForButton(PadButton::RightTrigger) == "speed_up");
    assert(zowi::gamepadTokenForButton(PadButton::LeftTrigger) == "speed_down");
    assert(zowi::gamepadTokenForButton(PadButton::Start).empty());
    assert(zowi::gamepadTokenForButton(PadButton::Back).empty());
    assert(zowi::gamepadTokenForButton(PadButton::Guide).empty());
    assert(zowi::gamepadTokenForButton(PadButton::LeftStick).empty());
    std::cout << "OK" << std::endl;
}

// The pad uses tokens the keyboard already has, so KeyActions knows every one.
void test_same_tokens_as_keyboard() {
    std::cout << "test_same_tokens_as_keyboard: " << std::flush;
    assert(zowi::keyTokenForChar(U'q') == zowi::gamepadTokenForButton(PadButton::DpadLeft));
    assert(zowi::keyTokenForChar(U'e') == zowi::gamepadTokenForButton(PadButton::DpadRight));
    assert(zowi::keyTokenForChar(U'+') == zowi::gamepadTokenForButton(PadButton::RightTrigger));
    assert(zowi::keyTokenForChar(U'-') == zowi::gamepadTokenForButton(PadButton::LeftTrigger));
    std::cout << "OK" << std::endl;
}

void test_stick() {
    std::cout << "test_stick: " << std::flush;
    zowi::StickDirection stick;
    assert(stick.update(0.0f, 0.0f).empty());
    assert(stick.update(0.2f, -0.4f).empty());                 // inside the dead zone
    assert(stick.update(0.1f, -0.6f) == "up");                  // past 0.5 upwards
    assert(stick.update(0.0f, -0.35f) == "up");                 // still above the release point
    assert(stick.update(0.0f, -0.2f).empty());                  // back under 0.3: stops
    assert(stick.update(-0.9f, 0.3f) == "turn_left");           // x dominates
    assert(stick.update(-0.4f, 0.45f) == "turn_left");          // kept while pushed left
    assert(stick.update(-0.1f, 0.8f) == "down");                // let go left, pushed down
    assert(stick.update(0.7f, 0.1f) == "turn_right");
    stick.reset();
    assert(stick.current().empty());
    std::cout << "OK" << std::endl;
}

void test_triggers() {
    std::cout << "test_triggers: " << std::flush;
    assert(!zowi::triggerPressed(0.4f, false));
    assert(zowi::triggerPressed(0.6f, false));
    assert(zowi::triggerPressed(0.35f, true));                  // hysteresis
    assert(!zowi::triggerPressed(0.2f, true));
    std::cout << "OK" << std::endl;
}

int main() {
    test_buttons();
    test_same_tokens_as_keyboard();
    test_stick();
    test_triggers();
    std::cout << "\nAll gamepad map tests passed!" << std::endl;
    return 0;
}
