#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00898C28, as its methods read it: the body
// at 0x004E5440 stores it at +0x00 (at 0x004E545D); its slots hold
// 0x004D9350, 0x004F4B70. Offsets are from the bodies at 0x004E5440,
// 0x004F4B70; the size is not known (no allocation site read).
struct Class_00898C28 {
    unsigned field_0;
    unsigned char pad_4[0x40];
    void* field_44;
};

static_assert(offsetof(Class_00898C28, field_0) == 0x0);
static_assert(offsetof(Class_00898C28, field_44) == 0x44);

}  // namespace nfs::audio
