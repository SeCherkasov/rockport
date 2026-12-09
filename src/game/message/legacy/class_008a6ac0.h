#pragma once

#include <cstddef>

namespace nfs::message {

// The class whose vtable is at 0x008A6AC0, as its methods read it. The
// table is stored at +0x0 by 0x00621840. Offsets are from the bodies at
// 0x00621840; the size is not known (no allocation read).
struct Class_008A6AC0 {
    unsigned field_0;
    unsigned char pad_4[0x4];
    void* field_8;
    void* field_c;
};
static_assert(offsetof(Class_008A6AC0, field_0) == 0x0);
static_assert(offsetof(Class_008A6AC0, field_8) == 0x8);
static_assert(offsetof(Class_008A6AC0, field_c) == 0xc);

}  // namespace nfs::message
