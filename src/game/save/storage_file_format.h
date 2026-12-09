#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace nfs::save {

inline constexpr std::uint32_t kSaveFileMagic = 0x4d433032u;

// MC02 disk record, read and written verbatim by the storage backend.
// These are file words, never host pointers or pointer-sized integers.
struct SaveFileHeader {
    std::uint32_t magic;
    std::int32_t fileBytes;
    std::int32_t firstBytes;
    std::int32_t secondBytes;
    std::int32_t firstChecksum;
    std::int32_t secondChecksum;
    std::int32_t headerChecksum;

    void Clear();
    void Construct(unsigned first, unsigned second, unsigned total,
                   unsigned firstSum, unsigned secondSum);
};

static_assert(std::endian::native == std::endian::little);
static_assert(std::is_standard_layout_v<SaveFileHeader>);
static_assert(std::is_trivially_copyable_v<SaveFileHeader>);
static_assert(sizeof(SaveFileHeader) == 0x1c);
static_assert(alignof(SaveFileHeader) == 4);
static_assert(offsetof(SaveFileHeader, magic) == 0x00);
static_assert(offsetof(SaveFileHeader, fileBytes) == 0x04);
static_assert(offsetof(SaveFileHeader, firstBytes) == 0x08);
static_assert(offsetof(SaveFileHeader, secondBytes) == 0x0c);
static_assert(offsetof(SaveFileHeader, firstChecksum) == 0x10);
static_assert(offsetof(SaveFileHeader, secondChecksum) == 0x14);
static_assert(offsetof(SaveFileHeader, headerChecksum) == 0x18);

// The original MC02 CRC seeds itself from the first four big-endian bytes.
std::int32_t SaveFileChecksum(const void* data, std::int32_t length);
bool SaveFileHeaderMatches(const SaveFileHeader& header, std::int32_t fileBytes);

}  // namespace nfs::save
