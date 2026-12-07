// Every key of the shared keyboard map (CLI `control` and Gamepad screen).
#include <cassert>
#include <string>
#include "zowi/key_map.h"

using zowi::keyTokenForChar;

static void expectKey(char32_t lower, const char *token)
{
    assert(keyTokenForChar(lower) == token);
    if (lower >= U'a' && lower <= U'z')
        assert(keyTokenForChar(lower - U'a' + U'A') == token);  // case-insensitive
}

int main()
{
    expectKey(U'w', "up");
    expectKey(U's', "down");
    expectKey(U'a', "left");
    expectKey(U'd', "right");
    expectKey(U'q', "turn_left");
    expectKey(U'e', "turn_right");
    expectKey(U'+', "speed_up");
    expectKey(U'-', "speed_down");
    expectKey(U'u', "move_5");
    expectKey(U'v', "move_8");
    expectKey(U'1', "move_9");
    expectKey(U'2', "move_10");
    expectKey(U'j', "move_11");
    expectKey(U'f', "move_12");
    expectKey(U'r', "move_13");
    expectKey(U't', "move_14");
    expectKey(U'b', "move_15");
    expectKey(U'g', "move_16");
    expectKey(U'k', "move_17");
    expectKey(U'o', "move_18");
    expectKey(U'z', "move_19");
    expectKey(U'3', "move_20");

    // Keys with no action.
    for (char32_t c : {U' ', U'x', U'y', U'0', U'4', U'9', U'\n', U'\x1b', U'\u00f1'})
        assert(keyTokenForChar(c).empty());
    return 0;
}
