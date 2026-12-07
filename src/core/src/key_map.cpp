#include "zowi/key_map.h"

namespace zowi {

std::string keyTokenForChar(char32_t ch)
{
    if (ch >= U'A' && ch <= U'Z') ch = ch - U'A' + U'a';

    switch (ch) {
        case U'w': return "up";
        case U's': return "down";
        case U'a': return "left";
        case U'd': return "right";
        case U'q': return "turn_left";
        case U'e': return "turn_right";
        case U'+': return "speed_up";
        case U'-': return "speed_down";
        // Mnemonic action keys.
        case U'j': return "move_11";  // jump
        case U'u': return "move_5";   // updown
        case U'v': return "move_8";   // swing
        case U'f': return "move_12";  // flapping-left
        case U'r': return "move_13";  // flapping-right
        case U't': return "move_14";  // tiptoe-swing
        case U'b': return "move_15";  // bend-forward
        case U'g': return "move_16";  // bend-backward
        case U'k': return "move_17";  // shake-leg-left
        case U'o': return "move_18";  // shake-leg-right
        case U'z': return "move_19";  // jitter
        // The three actions without a mnemonic letter.
        case U'1': return "move_9";   // crusaito-forward
        case U'2': return "move_10";  // crusaito-backward
        case U'3': return "move_20";  // ascending-turn
        default:   return "";
    }
}

} // namespace zowi
