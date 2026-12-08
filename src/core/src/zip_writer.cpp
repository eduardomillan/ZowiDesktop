#include <zowi/zip_writer.h>

#include <array>
#include <ctime>
#include <fstream>

namespace zowi {

namespace {

std::array<std::uint32_t, 256> makeCrcTable()
{
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t n = 0; n < 256; ++n) {
        std::uint32_t c = n;
        for (int k = 0; k < 8; ++k)
            c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        table[n] = c;
    }
    return table;
}

void put16(std::string &out, std::uint16_t v)
{
    out += static_cast<char>(v & 0xFF);
    out += static_cast<char>((v >> 8) & 0xFF);
}

void put32(std::string &out, std::uint32_t v)
{
    put16(out, static_cast<std::uint16_t>(v & 0xFFFF));
    put16(out, static_cast<std::uint16_t>((v >> 16) & 0xFFFF));
}

// MS-DOS date and time of "now" (local time), as ZIP stores them.
void dosDateTime(std::uint16_t &date, std::uint16_t &time)
{
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    const int year = local.tm_year + 1900 - 1980;
    date = static_cast<std::uint16_t>(((year < 0 ? 0 : year) << 9) | ((local.tm_mon + 1) << 5) | local.tm_mday);
    time = static_cast<std::uint16_t>((local.tm_hour << 11) | (local.tm_min << 5) | (local.tm_sec / 2));
}

constexpr std::uint16_t kVersion = 20;     // 2.0: needed to extract stored entries
constexpr std::uint16_t kFlagUtf8 = 0x0800; // names are UTF-8
constexpr std::uint16_t kMethodStored = 0;

} // namespace

std::uint32_t crc32(const std::string &data)
{
    static const std::array<std::uint32_t, 256> table = makeCrcTable();
    std::uint32_t crc = 0xFFFFFFFFu;
    for (const char ch : data)
        crc = table[(crc ^ static_cast<std::uint8_t>(ch)) & 0xFFu] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

void ZipWriter::addFile(const std::string &name, const std::string &content)
{
    m_entries.push_back({name, content});
}

std::string ZipWriter::build() const
{
    std::uint16_t date = 0, time = 0;
    dosDateTime(date, time);

    std::string out;
    std::vector<std::uint32_t> offsets;
    for (const auto &entry : m_entries) {
        offsets.push_back(static_cast<std::uint32_t>(out.size()));
        const std::uint32_t crc = crc32(entry.content);
        const auto size = static_cast<std::uint32_t>(entry.content.size());
        put32(out, 0x04034b50);                 // local file header
        put16(out, kVersion);
        put16(out, kFlagUtf8);
        put16(out, kMethodStored);
        put16(out, time);
        put16(out, date);
        put32(out, crc);
        put32(out, size);                       // compressed size (stored)
        put32(out, size);                       // uncompressed size
        put16(out, static_cast<std::uint16_t>(entry.name.size()));
        put16(out, 0);                          // extra field length
        out += entry.name;
        out += entry.content;
    }

    const auto centralStart = static_cast<std::uint32_t>(out.size());
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        const auto &entry = m_entries[i];
        const std::uint32_t crc = crc32(entry.content);
        const auto size = static_cast<std::uint32_t>(entry.content.size());
        put32(out, 0x02014b50);                 // central directory header
        put16(out, kVersion);                   // made by
        put16(out, kVersion);                   // needed to extract
        put16(out, kFlagUtf8);
        put16(out, kMethodStored);
        put16(out, time);
        put16(out, date);
        put32(out, crc);
        put32(out, size);
        put32(out, size);
        put16(out, static_cast<std::uint16_t>(entry.name.size()));
        put16(out, 0);                          // extra field length
        put16(out, 0);                          // comment length
        put16(out, 0);                          // disk number start
        put16(out, 0);                          // internal attributes
        put32(out, 0);                          // external attributes
        put32(out, offsets[i]);                 // offset of the local header
        out += entry.name;
    }
    const auto centralSize = static_cast<std::uint32_t>(out.size()) - centralStart;

    put32(out, 0x06054b50);                     // end of central directory
    put16(out, 0);                              // disk number
    put16(out, 0);                              // disk with the central directory
    put16(out, static_cast<std::uint16_t>(m_entries.size()));
    put16(out, static_cast<std::uint16_t>(m_entries.size()));
    put32(out, centralSize);
    put32(out, centralStart);
    put16(out, 0);                              // comment length
    return out;
}

bool ZipWriter::writeTo(const std::string &path) const
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return false;
    const std::string bytes = build();
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    file.close();
    return !file.fail();
}

} // namespace zowi
