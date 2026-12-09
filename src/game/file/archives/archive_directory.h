#pragma once
#include <cstddef>
#include <cstdint>

namespace nfs::file {
// Disk records contain IDs and image-relative offsets, never process pointers.
using ArchiveOffset = std::uint32_t;
using ArchiveKey = std::uint16_t;
struct ArchiveKeyEntry { ArchiveKey key; std::uint16_t index; };
struct ArchiveKeyTable {
    std::uint32_t unk_00[2];
    std::uint32_t count;
    std::uint32_t unk_0c;
    int Find(unsigned key) const;
};
static_assert(sizeof(ArchiveKeyEntry) == 4);
static_assert(offsetof(ArchiveKeyEntry, key) == 0);
static_assert(offsetof(ArchiveKeyEntry, index) == 2);
static_assert(sizeof(ArchiveKeyTable) == 0x10);
static_assert(offsetof(ArchiveKeyTable, unk_0c) == 0xc);
static_assert(offsetof(ArchiveKeyTable, count) == 8);

struct ArchiveDirectoryHeader {
    std::uint32_t unk_00;
    ArchiveOffset keyTableOffset;
    std::uint32_t flags;
    std::uint16_t sectionCount;
    std::uint16_t activeSection;
};
static_assert(sizeof(ArchiveDirectoryHeader) == 0x10);
static_assert(offsetof(ArchiveDirectoryHeader, keyTableOffset) == 4);
static_assert(offsetof(ArchiveDirectoryHeader, flags) == 8);
static_assert(offsetof(ArchiveDirectoryHeader, sectionCount) == 0xc);
static_assert(offsetof(ArchiveDirectoryHeader, activeSection) == 0xe);
struct ArchiveSection {
    std::uint32_t unk_00[3];
    std::int32_t count;
};
static_assert(sizeof(ArchiveSection) == 0x10);
static_assert(offsetof(ArchiveSection, count) == 0xc);

class ArchiveDirectory {
public:
    explicit ArchiveDirectory(void* image) : header_(static_cast<ArchiveDirectoryHeader*>(image)) {}
    unsigned ActiveSection() const { return header_->activeSection; }
    unsigned SectionCount() const { return header_->sectionCount; }
    unsigned HasKeyTable() const { return header_->flags & 1; }
    unsigned EntryCount() const;
    void* Entry(int number) const;
    static int CompareKeys(const void* first, const void* second);
private:
    ArchiveSection* Section() const;
    // Process state: the borrowed image address follows the native pointer ABI.
    ArchiveDirectoryHeader* header_;
};
static_assert(sizeof(ArchiveDirectory) == sizeof(ArchiveDirectoryHeader*));
static_assert(alignof(ArchiveDirectory) == alignof(ArchiveDirectoryHeader*));
}  // namespace nfs::file
