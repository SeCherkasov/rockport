#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00895D58, as its methods read it: its slots
// hold 0x0049E190. Offsets are from the bodies at 0x0049E190; the size is
// not known (no allocation site read).
struct Class_00895D58 {
    unsigned char pad_0[0xc];
    void* field_c;
};

static_assert(offsetof(Class_00895D58, field_c) == 0xc);

}  // namespace nfs::audio
