#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x008A66F8, as its methods read it. Read from
// the original: 0x006253F0 stores it at +0x00 (0x00625406). Offsets are from
// the bodies at 0x006253F0; the size is not known.
struct Class_008A66F8 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char field_c;
};
static_assert(offsetof(Class_008A66F8, field_0) == 0x0);
static_assert(offsetof(Class_008A66F8, field_8) == 0x8);
static_assert(offsetof(Class_008A66F8, field_c) == 0xc);

}  // namespace nfs::audio
