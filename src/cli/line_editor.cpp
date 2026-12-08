#include "line_editor.h"

#include "cli_state.h"
#include "cli_util.h"

#include <iostream>

#ifndef _WIN32
#include <sys/select.h>
#include <unistd.h>
#endif

namespace zowi_cli {

#ifndef _WIN32

namespace {

// One byte from the terminal. timeoutMs < 0 waits as long as needed.
// -1: nothing (timeout, or a signal such as Ctrl-C), -2: end of the input.
int readTerminalByte(int timeoutMs)
{
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(g_stdinFd, &fds);
    struct timeval tv{timeoutMs / 1000, (timeoutMs % 1000) * 1000};
    const int ready = select(g_stdinFd + 1, &fds, nullptr, nullptr, timeoutMs < 0 ? nullptr : &tv);
    if (ready <= 0) return -1;
    unsigned char byte;
    const ssize_t n = read(g_stdinFd, &byte, 1);
    if (n == 0) return -2;
    return n == 1 ? byte : -1;
}

// Removes the last character, with all the bytes of a UTF-8 character (á, ñ...).
void popCharacter(std::string &text)
{
    while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80) text.pop_back();
    if (!text.empty()) text.pop_back();
}

} // namespace

bool readShellLine(const std::string &prompt, zowi::ShellHistory &history, std::string &out)
{
    out.clear();
    if (g_quit.load()) return false;
    if (!enableRawMode()) {
        std::cout << prompt << std::flush;
        return static_cast<bool>(std::getline(std::cin, out));
    }

    std::string buffer;
    auto redraw = [&] { std::cout << "\r\x1b[K" << prompt << buffer << std::flush; };
    std::cout << prompt << std::flush;

    bool accepted = false;
    while (true) {
        const int c = readTerminalByte(-1);
        if (c == -2) break;                                   // end of input
        if (c == -1) {
            if (g_quit.load()) break;                         // Ctrl-C (SIGINT)
            continue;
        }
        if (c == '\r' || c == '\n') {                         // Enter
            accepted = true;
            break;
        }
        if (c == 0x03) break;                                 // Ctrl-C as a byte
        if (c == 0x04) {                                      // Ctrl-D: end on an empty line
            if (buffer.empty()) break;
            continue;
        }
        if (c == 0x7f || c == 0x08) {                         // backspace
            if (!buffer.empty()) {
                popCharacter(buffer);
                std::cout << "\b \b" << std::flush;
            }
            continue;
        }
        if (c == 0x15) {                                      // Ctrl-U: clear the line
            buffer.clear();
            redraw();
            continue;
        }
        if (c == 0x1b) {                                      // escape sequence
            const int b1 = readTerminalByte(50);
            if (b1 != '[' && b1 != 'O') continue;
            const int b2 = readTerminalByte(50);
            if (b2 == 'A') {
                buffer = history.up(buffer);
                redraw();
            } else if (b2 == 'B') {
                buffer = history.down();
                redraw();
            } else if (b2 >= '0' && b2 <= '9') {
                // Keys such as Delete (ESC [ 3 ~): read to the end and ignore them.
                int b = b2;
                while (b != '~' && b >= 0) b = readTerminalByte(50);
            }
            continue;                                         // left/right and others: ignored
        }
        if (c >= 0x20) {                                      // printable, UTF-8 bytes included
            buffer += static_cast<char>(c);
            std::cout << static_cast<char>(c) << std::flush;
        }
    }

    disableRawMode();
    std::cout << "\n" << std::flush;
    if (!accepted) return false;
    out = buffer;
    return true;
}

#else // Windows: the raw console reader is planned (docs/project/ZOWI_CLI_SHELL.md, "Command history").

bool readShellLine(const std::string &prompt, zowi::ShellHistory &, std::string &out)
{
    out.clear();
    if (g_quit.load()) return false;
    std::cout << prompt << std::flush;
    return static_cast<bool>(std::getline(std::cin, out));
}

#endif

} // namespace zowi_cli
