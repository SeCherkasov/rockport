#pragma once

#include <cstddef>

namespace nfs::audio {

// Csis::Class, as its methods read it. Offsets and types are from the
// bodies at 0x00831182; the size is not proven, so it is not asserted.
// The field at +0x4 is from the body at 0x00830EAB.
struct Csis_Class {
    unsigned char pad_0[0x4];
    int field_4;
    unsigned char pad_8[0x4];
    void* field_c;
};

static_assert(offsetof(Csis_Class, field_4) == 0x4);
static_assert(offsetof(Csis_Class, field_c) == 0xc);

}  // namespace nfs::audio
