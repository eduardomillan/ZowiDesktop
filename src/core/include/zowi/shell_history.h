#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Command history of `zowi_cli shell` (arrow-up recall, like bash). In memory, one
// shell session only; Qt-free so the rules are unit-tested (test_shell_history).
namespace zowi {

class ShellHistory {
public:
    static constexpr std::size_t kMaxEntries = 200;

    // Remembers a submitted line. Blank lines and a repeat of the last line are not
    // stored; past kMaxEntries the oldest line goes. Navigation starts again at the bottom.
    void add(const std::string &line);

    bool empty() const { return m_lines.empty(); }
    std::size_t size() const { return m_lines.size(); }

    // Up arrow: the previous (older) line. The first press keeps `draft`, the text being
    // typed, so that down can give it back. At the oldest line it stays there.
    std::string up(const std::string &draft);
    // Down arrow: the next (newer) line; past the newest one, the draft again.
    std::string down();

private:
    std::vector<std::string> m_lines;
    std::size_t m_index = 0;   // == m_lines.size(): at the bottom (the draft)
    std::string m_draft;
};

} // namespace zowi
