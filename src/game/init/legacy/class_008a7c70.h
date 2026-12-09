#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A7C70, as its methods read it. The
// table: the constructor 0x00639F20 stores it at +0x0 (0x00639F61). Offsets
// are from the body at 0x00639F20; the size is not known.
struct Class_008A7C70 {
    unsigned field_0;
    int field_4;
    int field_8;
    void* field_c;
    void* field_10;
    void* field_14;
};
static_assert(offsetof(Class_008A7C70, field_0) == 0x0);
static_assert(offsetof(Class_008A7C70, field_4) == 0x4);
static_assert(offsetof(Class_008A7C70, field_8) == 0x8);
static_assert(offsetof(Class_008A7C70, field_c) == 0xc);
static_assert(offsetof(Class_008A7C70, field_10) == 0x10);
static_assert(offsetof(Class_008A7C70, field_14) == 0x14);

}  // namespace nfs::init
