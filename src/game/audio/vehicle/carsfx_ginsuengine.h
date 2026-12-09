#pragma once

#include <cstddef>

namespace nfs::audio {

// CARSFX_GinsuEngine, as its methods read it. Offsets are from the bodies at
// 0x004EDFD0; the size is not known (no constructor read).
struct CARSFX_GinsuEngine {
    unsigned char pad_0[0x18];
    void* field_18;
    unsigned char pad_1c[0x30];
    unsigned char field_4c;
};

static_assert(offsetof(CARSFX_GinsuEngine, field_18) == 0x18);
static_assert(offsetof(CARSFX_GinsuEngine, field_4c) == 0x4c);

}  // namespace nfs::audio
