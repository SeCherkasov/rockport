#pragma once

#include <cstddef>

namespace nfs::world {

// ScenerySectionHeader, as its methods read it. Offsets and types are from
// the bodies at 0x00729120; the size is not proven, so it is not asserted.
struct ScenerySectionHeader {
    unsigned char pad_0[0x18];
    unsigned char* field_18;
    unsigned char pad_1c[0x4];
    unsigned char* field_20;
    unsigned char pad_24[0xc];
    unsigned char* field_30;
};

static_assert(offsetof(ScenerySectionHeader, field_18) == 0x18);
static_assert(offsetof(ScenerySectionHeader, field_20) == 0x20);
static_assert(offsetof(ScenerySectionHeader, field_30) == 0x30);

}  // namespace nfs::world
