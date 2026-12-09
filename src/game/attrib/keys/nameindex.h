#pragma once

#include "core/original.h"
#include <stddef.h>
#include <stdint.h>

namespace nfs::copy {
struct __attribute__((packed)) Data_008F6728_Row;
}

namespace nfs::attrib {

// 0x005D2AC0 walks name DWORDs at +4 in these 8-byte entries;
// 0x005D05A0 reads identifiers from the sorted copies.
struct NameIndexEntry {
    int32_t identifier;
    const char* name;
};

struct NameIndex {
    int32_t count;
    NameIndexEntry* source;
    NameIndexEntry* by_name;
    NameIndexEntry* by_id;

    // Signed identifier search and borrowed text lookup on the native table.
    static int NFS_THISCALL FindIdentifier(const NameIndex* self, int identifier);
    static const char* NFS_THISCALL FindName(const NameIndex* self, int identifier);
    static int CompareNames(const void* first, const void* second);
    static int CompareIdentifiers(const void* first, const void* second);
    static int NFS_THISCALL FindNamePosition(const NameIndex* self, const char* name);
    static int NFS_THISCALL FindIdentifierByName(const NameIndex* self, const char* name);
    // 0x005D2AC0: ECX=index, row table on stack, ret 4; returns self.
    static void* NFS_THISCALL BuildSortedCopies(
        NameIndex* self, ::nfs::copy::Data_008F6728_Row* rows);
};

static_assert(offsetof(NameIndexEntry, identifier) == 0x0);
static_assert(offsetof(NameIndexEntry, name) == 0x4);
static_assert(sizeof(NameIndexEntry) == 0x8);
static_assert(offsetof(NameIndex, count) == 0x0);
static_assert(offsetof(NameIndex, source) == 0x4);
static_assert(offsetof(NameIndex, by_name) == 0x8);
static_assert(offsetof(NameIndex, by_id) == 0xc);
static_assert(sizeof(NameIndex) == 0x10);

}  // namespace nfs::attrib
