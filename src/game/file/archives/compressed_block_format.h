#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::file {

enum class CompressedBlockTag : std::uint32_t {
    Raw = 0x57574152u,
    Huffman = 0x46465548u,
    Jdlz = 0x5a4c444au,
    Comp = 0x504d4f43u,
};

// The prefix can be unaligned. Keep the byte widths and permit access through
// both this header and other views of the same source or destination buffer.
struct __attribute__((packed, may_alias)) CompressedBlockHeader {
    static constexpr unsigned kSize = 0x10u;
    static constexpr unsigned kVersion = 1u;
    static constexpr unsigned kJdlzVersion = 2u;
    static constexpr unsigned kJdlzPrefixBytes = kSize + 2u;
    static constexpr unsigned short kCompRawMode = 1u;

    CompressedBlockTag tag;
    std::uint8_t version;
    std::uint8_t headerBytes;
    std::uint16_t formatWord; // COMP mode; zero in the other encoders.
    std::uint32_t plainBytes;
    // Counts payload bytes for RAWW/HUFF and the whole block for JDLZ/COMP.
    std::uint32_t storedLength;
};
static_assert(sizeof(CompressedBlockHeader) == CompressedBlockHeader::kSize);
static_assert(alignof(CompressedBlockHeader) == 1);
static_assert(offsetof(CompressedBlockHeader, tag) == 0);
static_assert(offsetof(CompressedBlockHeader, version) == 4);
static_assert(offsetof(CompressedBlockHeader, headerBytes) == 5);
static_assert(offsetof(CompressedBlockHeader, formatWord) == 6);
static_assert(offsetof(CompressedBlockHeader, plainBytes) == 8);
static_assert(offsetof(CompressedBlockHeader, storedLength) == 0x0c);

} // namespace nfs::file
