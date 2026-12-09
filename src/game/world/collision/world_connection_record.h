#pragma once

#include <cstddef>

namespace nfs::world {

// Observed prefix of the server's 0x70-byte allocation; padding stays untouched.
struct __attribute__((may_alias)) WorldConnectionRecord {
    unsigned volatile matrixBits[16];
    unsigned volatile firstViewBits[3];
    unsigned unknown4c;
    unsigned volatile secondViewBits[3];
    unsigned unknown5c;
    unsigned volatile unknown60;
    unsigned volatile references;

    WorldConnectionRecord* Initialize();
    void ClearCachedViews();
};
static_assert(offsetof(WorldConnectionRecord, firstViewBits) == 0x40);
static_assert(offsetof(WorldConnectionRecord, secondViewBits) == 0x50);
static_assert(offsetof(WorldConnectionRecord, unknown60) == 0x60);
static_assert(offsetof(WorldConnectionRecord, references) == 0x64);

}  // namespace nfs::world
