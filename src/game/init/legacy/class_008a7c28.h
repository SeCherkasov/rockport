#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A7C28, as its methods read it. The
// table is tied to the class: the constructor 0x006388F0 stores it (at
// 0x0063892A). The other bodies get `this` passed on from those; each link
// is checked against the original. Offsets are from the bodies at
// 0x006388F0, 0x006389C0; the size is not known (no allocation read).
struct Class_008A7C28 {
    unsigned field_0;
    unsigned field_4;
    void* field_8;
    void* field_c;
    void* field_10;
};
static_assert(offsetof(Class_008A7C28, field_0) == 0x0);
static_assert(offsetof(Class_008A7C28, field_4) == 0x4);
static_assert(offsetof(Class_008A7C28, field_8) == 0x8);
static_assert(offsetof(Class_008A7C28, field_c) == 0xc);
static_assert(offsetof(Class_008A7C28, field_10) == 0x10);

}  // namespace nfs::init
