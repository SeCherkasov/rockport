#pragma once

#include <cstddef>

namespace nfs::attrib {
struct ChunkImage;

struct AttributePackRecord {
    unsigned nameOffset;
    unsigned dataSize;
    unsigned imageSize;
    unsigned dataOffset;
    unsigned imageOffset;
};
static_assert(sizeof(AttributePackRecord) == 20);

// On-disk VPAK header. Offsets are relative to the mapped file, not pointers.
struct AttributePack {
    unsigned magic;
    int count;
    unsigned namesOffset;
    unsigned namesSize;
    AttributePackRecord records[1];

    int FindEntry(const char* name) const;
    ChunkImage* LoadEntry(const char* name, void** copiedData, unsigned heapFlags);
};
static_assert(offsetof(AttributePack, records) == 0x10);
}  // namespace nfs::attrib
