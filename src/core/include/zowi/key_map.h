#pragma once

#include <string>

namespace zowi {

// Shared keyboard map: the same keys drive the robot in the CLI `control`
// command (terminal) and in the Gamepad screen (Qt key events). Each consumer
// only reads its keys (terminal bytes / Qt events); the meaning of a printable
// character lives here so that Linux, Windows and the GUI never drift apart.
//
// Tokens: "up", "down", "left", "right", "turn_left", "turn_right",
// "speed_up", "speed_down" and "move_<id>" (firmware MoveID, 5..20).
// Arrow keys and Esc/Ctrl-C are not characters: each consumer maps them itself
// to "up"/"down"/"left"/"right" and "quit".

// Maps a printable character (case-insensitive) to a token; "" if it has none.
std::string keyTokenForChar(char32_t ch);

} // namespace zowi
