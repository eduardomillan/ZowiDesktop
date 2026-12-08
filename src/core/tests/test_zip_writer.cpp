#include <zowi/zip_writer.h>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace zowi;

static std::uint32_t le32(const std::string &b, std::size_t at) {
    return static_cast<std::uint8_t>(b[at]) | (static_cast<std::uint8_t>(b[at + 1]) << 8) |
           (static_cast<std::uint8_t>(b[at + 2]) << 16) | (static_cast<std::uint32_t>(static_cast<std::uint8_t>(b[at + 3])) << 24);
}
static std::uint16_t le16(const std::string &b, std::size_t at) {
    return static_cast<std::uint16_t>(static_cast<std::uint8_t>(b[at]) | (static_cast<std::uint8_t>(b[at + 1]) << 8));
}

static void testCrc32() {
    std::cout << "test_crc32: " << std::flush;
    assert(crc32("123456789") == 0xCBF43926u);   // the standard check value
    assert(crc32("") == 0u);
    std::cout << "OK" << std::endl;
}

static void testEmptyArchive() {
    std::cout << "test_empty_archive: " << std::flush;
    ZipWriter zip;
    const std::string bytes = zip.build();
    assert(bytes.size() == 22);                   // just the end-of-directory record
    assert(bytes.compare(0, 4, std::string("PK\x05\x06", 4)) == 0);
    assert(le16(bytes, 8) == 0 && le16(bytes, 10) == 0);
    std::cout << "OK" << std::endl;
}

static void testTwoEntries() {
    std::cout << "test_two_entries: " << std::flush;
    ZipWriter zip;
    zip.addFile("logs/ZowiCLI-2026-12-08.log", "first line\nsecond line\n");
    zip.addFile("doctor.txt", "all good");
    assert(zip.entryCount() == 2);
    const std::string bytes = zip.build();

    // Local header of the first entry: signature, method stored, CRC and sizes.
    assert(bytes.compare(0, 4, std::string("PK\x03\x04", 4)) == 0);
    assert(le16(bytes, 8) == 0);                  // stored
    assert(le32(bytes, 14) == crc32("first line\nsecond line\n"));
    assert(le32(bytes, 18) == 23 && le32(bytes, 22) == 23);
    assert(bytes.find("logs/ZowiCLI-2026-12-08.log") == 30);
    assert(bytes.find("first line\nsecond line\n") != std::string::npos);
    assert(bytes.find("all good") != std::string::npos);

    // End of central directory: two entries, and the directory starts where it says.
    const std::size_t eocd = bytes.size() - 22;
    assert(bytes.compare(eocd, 4, std::string("PK\x05\x06", 4)) == 0);
    assert(le16(bytes, eocd + 8) == 2 && le16(bytes, eocd + 10) == 2);
    const std::uint32_t centralStart = le32(bytes, eocd + 16);
    assert(bytes.compare(centralStart, 4, std::string("PK\x01\x02", 4)) == 0);
    assert(centralStart + le32(bytes, eocd + 12) == eocd);
    std::cout << "OK" << std::endl;
}

static void testWriteToFile() {
    std::cout << "test_write_to_file: " << std::flush;
    const auto dir = std::filesystem::temp_directory_path() / "zowi_zip_test";
    std::filesystem::create_directories(dir);
    const std::string path = (dir / "bundle.zip").string();
    ZipWriter zip;
    zip.addFile("a.txt", "hello");
    assert(zip.writeTo(path));
    std::ifstream in(path, std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    assert(bytes.size() == zip.build().size());   // the timestamp may change between two builds, the size does not
    assert(!zip.writeTo((dir / "missing-folder" / "x.zip").string()));
    std::filesystem::remove_all(dir);
    std::cout << "OK" << std::endl;
}

int main() {
    testCrc32();
    testEmptyArchive();
    testTwoEntries();
    testWriteToFile();
    std::cout << "\nAll zip writer tests passed!" << std::endl;
    return 0;
}
