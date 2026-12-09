#pragma once

#include <cstddef>

namespace nfs::audio {

// Csis::ClassData, as its methods read it. Offsets and types are from the
// bodies at 0x00830F0B; the size is not proven, so it is not asserted.
struct Csis_ClassData {
    unsigned char pad_0[0x8];
    void* field_8;
};

static_assert(offsetof(Csis_ClassData, field_8) == 0x8);

}  // namespace nfs::audio
