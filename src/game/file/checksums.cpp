#include "game/file/checksums.h"

#include <array>
#include <cstdint>

namespace nfs::file {
namespace {
template<bool Reflected>
constexpr std::array<std::uint32_t, 256> MakeCrcTable(std::uint32_t polynomial) {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t index = 0; index < table.size(); ++index) {
        std::uint32_t remainder = Reflected ? index : index << 24;
        for (unsigned bit = 0; bit < 8; ++bit) {
            if constexpr (Reflected) {
                remainder = (remainder >> 1) ^ ((remainder & 1u) ? polynomial : 0u);
            } else {
                remainder = (remainder << 1) ^ ((remainder & 0x80000000u) ? polynomial : 0u);
            }
        }
        table[index] = remainder;
    }
    return table;
}

constexpr auto kDirectoryCrcTable = MakeCrcTable<false>(0x04c11db7u);
// Keep the original dword entries for the reflected CRC-16 table.
constexpr auto kAccumulatorCrcTable = MakeCrcTable<true>(0xa001u);

const std::uint32_t* DirectoryTable() {
    return kDirectoryCrcTable.data();
}

const std::uint32_t* AccumulatorTable() {
    return kAccumulatorCrcTable.data();
}
}  // namespace

int FileChecksums::Directory(const void* data, int bytes) {
    if (bytes < 4) return 0;
    const auto* cursor = static_cast<const unsigned char*>(data);
    unsigned crc = (static_cast<unsigned>(cursor[0]) << 24) |
                   (static_cast<unsigned>(cursor[1]) << 16) |
                   (static_cast<unsigned>(cursor[2]) << 8) | cursor[3];
    cursor += 4;
    bytes -= 4;
    crc = ~crc;
    const auto* const table = DirectoryTable();
    while (bytes > 0) {
        crc = ((crc << 8) | *cursor) ^ table[crc >> 24];
        ++cursor;
        --bytes;
    }
    return static_cast<int>(~crc);
}
unsigned FileChecksums::Accumulate(const unsigned char* data, int bytes, unsigned seed) {
    unsigned crc = seed & 0xffffu;
    unsigned carry = 0;
    unsigned count = static_cast<unsigned>(bytes);
    // Keep the delayed table fold and signed decrement test of the file format.
    for (;;) {
        --count;
        if (static_cast<int>(count) < 0) break;
        crc ^= carry;
        const unsigned index = (*data ^ crc) & 0xffu;
        ++data;
        crc >>= 8;
        carry = AccumulatorTable()[index];
    }
    return crc ^ carry;
}
}  // namespace nfs::file
