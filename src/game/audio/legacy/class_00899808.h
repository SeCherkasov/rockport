#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00899808.
// It is written at +0 by 0x004F6650 (at 0x004F6679).
// The table holds 0x004DDDE0.
// Offsets are from the body at 0x004DDDE0;
// the size is not known.
struct Class_00899808 {
    unsigned char pad_0[0xc];
    void* field_c;
};

static_assert(offsetof(Class_00899808, field_c) == 0xc);

}  // namespace nfs::audio
