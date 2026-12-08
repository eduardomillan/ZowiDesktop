#include <zowi/shell_history.h>

namespace zowi {

void ShellHistory::add(const std::string &line)
{
    const bool blank = line.find_first_not_of(" \t\r\n") == std::string::npos;
    if (!blank && (m_lines.empty() || m_lines.back() != line)) {
        m_lines.push_back(line);
        if (m_lines.size() > kMaxEntries) m_lines.erase(m_lines.begin());
    }
    m_index = m_lines.size();
    m_draft.clear();
}

std::string ShellHistory::up(const std::string &draft)
{
    if (m_lines.empty()) return draft;
    if (m_index == m_lines.size()) m_draft = draft;
    if (m_index > 0) --m_index;
    return m_lines[m_index];
}

std::string ShellHistory::down()
{
    if (m_index >= m_lines.size()) return m_draft;
    ++m_index;
    return m_index == m_lines.size() ? m_draft : m_lines[m_index];
}

} // namespace zowi
