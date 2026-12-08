#pragma once

// Line input of the interactive `zowi_cli shell`, with command history (up/down arrows).

#include <string>

#include <zowi/shell_history.h>

namespace zowi_cli {

// Shows the prompt and reads one line. Up and down recall the history, backspace
// deletes a character, Ctrl-U clears the line. Returns false on Ctrl-D with an empty
// line, on Ctrl-C (g_quit) or at the end of the input, so the shell ends.
// POSIX: raw terminal mode only while the line is typed. Windows (for now) and a
// terminal that cannot switch mode: plain std::getline, without history.
bool readShellLine(const std::string &prompt, zowi::ShellHistory &history, std::string &out);

} // namespace zowi_cli
