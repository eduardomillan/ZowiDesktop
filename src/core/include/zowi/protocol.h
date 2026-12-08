#pragma once

#include <cstddef>
#include <string>

namespace zowi {

// Protocol framing — every robot message / command follows:
//   &&<cmd> [<value>]%%
//   (or the legacy line-based format: <cmd> <value>\n)
constexpr char kMessagePrefix[]   = "&&";
constexpr char kMessageTerminator[] = "%%";

// Command identifiers matching the firmware's ZowiSerialCommand handlers
// (defined in zowiLibs/arduinolibs/ZowiSerialCommand/).
// See docs/project/ZOWILIBS.md for the full protocol table.
enum class Command : char {
    // ── Outgoing commands (desktop → robot) ─────────────────
    Stop       = 'S',
    LED        = 'L',
    Buzzer     = 'T',
    Move       = 'M',
    Gesture    = 'H',
    Sing       = 'K',
    Trims      = 'C',
    Servo      = 'G',
    SetName    = 'R',

    // ── Query / request (desktop → robot) ───────────────────
    // The robot replies with a &&‑prefixed message of the same char + value.
    GetName      = 'E',
    GetDistance  = 'D',
    GetNoise     = 'N',
    GetBattery   = 'B',
    GetProgramId = 'I',

    // ── Acknowledge responses (robot → desktop) ─────────────
    Ack      = 'A',  // command received
    FinalAck = 'F',  // command fully processed (after EEPROM write, etc.)

    // ── Legacy line-based protocol (old firmware) ───────────
    // These are parsed in addition to the &&‑prefixed equivalents.
    LegacyName       = 'N',
    LegacyProgramId  = 'U',
    LegacyBattery    = 'B',
};

inline constexpr char toChar(Command cmd) { return static_cast<char>(cmd); }

// Build a firmware command string: "<cmd> [args]\r".
// The firmware's ZowiSerialCommand parses up to '\r' or '\n'.
//   makeCommand(Command::Stop)                  → "S\r"
//   makeCommand(Command::Move, "1 1000")        → "M 1 1000\r"
//   makeCommand(Command::SetName, "TestZowi")   → "R TestZowi\r"
//   makeCommand(Command::GetProgramId)           → "I\r"
inline std::string makeCommand(Command cmd, const std::string &args = {})
{
    std::string out(1, toChar(cmd));
    if (!args.empty()) {
        out += ' ';
        out += args;
    }
    out += '\r';
    return out;
}

// Returns the command character from a raw &&-prefixed message token,
// e.g. prefixedCommandChar("&&I ZOWI_Alarm_v2") → 'I'.
// Returns '\0' if the token does not start with the protocol prefix.
inline char prefixedCommandChar(const std::string &token)
{
    if (token.size() >= 2 && token[0] == kMessagePrefix[0] && token[1] == kMessagePrefix[1])
        return token.size() > 2 ? token[2] : '\0';
    return '\0';
}

// Longest robot name the firmware stores, in BYTES. zowiLibs (ZOWI_BASE_v2,
// receiveName) keeps the name in `char newZowiName[11]` and copies it with
// `while (*arg && k < 11)`, which leaves no room for the string terminator at
// 11, so 10 is the longest safe name. Names are plain ASCII letters (one byte each).
inline constexpr size_t kMaxRobotNameBytes = 10;

// Special names the firmware reads at start-up (ZOWI_BASE_v2): "$" is the factory
// name (the robot only "is born", then stores "#") and "#" means "not baptized yet"
// (a longer greeting). They are valid only as the whole name.
inline constexpr const char *kNameFactory = "$";
inline constexpr const char *kNameUnbaptized = "#";

// True when the name is safe to send as a SetName (R) argument: letters only —
// ASCII A-Z / a-z only — no accents or ñ (the firmware and its font handle plain
// ASCII), no digits, spaces, symbols or other scripts. The firmware command is
// space-delimited, so anything beyond a plain name (spaces included) risks
// being truncated or mangled by the ZowiSerialCommand parser. At most
// kMaxRobotNameBytes bytes (10): the firmware buffer is that small.
// The firmware's start-up names "$" and "#" are also accepted, alone.
//   isValidRobotName("Rebecowi")    → true
//   isValidRobotName("#")           → true (not baptized)
//   isValidRobotName("Árbol")       → false (accent)
//   isValidRobotName("Zowi-2")      → false (digit and symbol)
//   isValidRobotName("Abcdefghijk") → false (11 characters)
// True when a name read from the robot was never written: its memory is still blank (0xFF
// bytes) or holds no printable character, as in a board freshly flashed with the Zowi
// firmware. Such a name says nothing about which robot it is, so it cannot be used to
// tell robots apart.
inline bool isUnwrittenRobotName(const std::string &name)
{
    for (const unsigned char c : name)
        if (c >= 0x20 && c < 0x7F) return false;
    return true;   // empty, or only blank / control / high bytes
}

inline bool isValidRobotName(const std::string &name)
{
    if (name.empty() || name.size() > kMaxRobotNameBytes) return false;
    if (name == kNameFactory || name == kNameUnbaptized) return true;
    for (size_t i = 0; i < name.size();) {
        const unsigned char c = static_cast<unsigned char>(name[i]);
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            ++i;
            continue;
        }
        return false;
    }
    return true;
}

// Returns the value portion of a &&-prefixed message, i.e. everything after
// "&&X " (where X = command char). Returns empty string on mismatch.
//   prefixedCommandValue("&&E Zowi")  → "Zowi"
//   prefixedCommandValue("&&I App_v2") → "App_v2"
inline std::string prefixedCommandValue(const std::string &token)
{
    // Format: &&<cmd> <value>
    if (token.size() < 4) return {};
    if (token[0] != kMessagePrefix[0] || token[1] != kMessagePrefix[1]) return {};
    if (token[3] != ' ') return {};
    return token.substr(4);
}

} // namespace zowi
