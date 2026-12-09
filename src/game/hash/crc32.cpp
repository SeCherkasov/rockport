#include "game/hash/crc32.h"
#include "core/hook.h"
#include <array>

// bCalculateCrc32, zBWare.obj.

namespace nfs::hash {
namespace {
constexpr auto kCrc32Table = [] {
    constexpr unsigned polynomial = 0x04c11db7u;
    std::array<unsigned, 256> words{};
    for (unsigned index = 0; index < words.size(); ++index) {
        unsigned value = index << 24;
        for (unsigned bit = 0; bit < 8; ++bit) {
            const bool highBit = (value & 0x80000000u) != 0;
            value <<= 1;
            if (highBit) value ^= polynomial;
        }
        words[index] = value;
    }
    return words;
}();
static_assert(sizeof(kCrc32Table) == 0x400);
}  // namespace

// 0x0045CA60. A table-driven checksum over the block, and then over the length
// itself byte by byte -- the second walk shifts arithmetically and stops on the
// first non-positive remainder, exactly as the original does at 0x0045CAB7.
unsigned Crc32::Calculate(const void* block, int count, unsigned seed) {
    if (count <= 0) { return ~seed; }
    const auto* const data = static_cast<const unsigned char*>(block);
    const unsigned* const table = kCrc32Table.data();
    unsigned value = seed;
    for (int index = 0; index < count; ++index) {
        value = (value << 8) ^ table[((value >> 24) ^ data[index]) & 0xffu];
    }
    int tail = count;
    do {
        value = (value << 8) ^ table[((value >> 24) ^ static_cast<unsigned>(tail)) & 0xffu];
        tail >>= 8;
    } while (tail > 0);
    return ~value;
}

}  // namespace nfs::hash

NFS_BIND_CODE(0x0045ca60, nfs::hash::Crc32::Calculate);
NFS_DIAGNOSTIC_CODE(0x0045ca60, nfs::hash::Crc32::Calculate);
