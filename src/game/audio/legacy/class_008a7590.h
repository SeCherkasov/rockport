#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x008A7590, as its methods read it. The
// table: the constructor 0x006253D0 stores it at +0x0 (0x006253E1). Offsets
// are from the body at 0x006253D0; the size is not known.
struct Class_008A7590 {
    unsigned field_0;
    unsigned field_4;
    void* field_8;
    unsigned char field_c;
};
static_assert(offsetof(Class_008A7590, field_0) == 0x0);
static_assert(offsetof(Class_008A7590, field_4) == 0x4);
static_assert(offsetof(Class_008A7590, field_8) == 0x8);
static_assert(offsetof(Class_008A7590, field_c) == 0xc);

}  // namespace nfs::audio
