#pragma once

#include <cstdint>
#include <string>
#include <vector>

// A minimal ZIP archive writer (no compression: every entry is stored), for the support
// bundle (`zowi_cli support-bundle`). Qt-free; names are UTF-8 with '/' separators.
namespace zowi {

// CRC-32 (ISO 3309, as used by ZIP). crc32("123456789") is 0xCBF43926.
std::uint32_t crc32(const std::string &data);

class ZipWriter {
public:
    void addFile(const std::string &name, const std::string &content);
    std::size_t entryCount() const { return m_entries.size(); }

    // The whole archive as bytes.
    std::string build() const;
    // Writes the archive to a file; false when the file cannot be written.
    bool writeTo(const std::string &path) const;

private:
    struct Entry {
        std::string name;
        std::string content;
    };
    std::vector<Entry> m_entries;
};

} // namespace zowi
