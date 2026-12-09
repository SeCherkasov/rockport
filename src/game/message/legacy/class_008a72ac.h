#pragma once

#include <cstddef>

namespace nfs::message {

// The class whose vtable is at 0x008A72AC, as its methods read it. Offsets are
// from the bodies at 0x00624540 (stores the table at +0x00); the size is not
// known (no allocation site read).
struct Class_008A72AC {
    unsigned field_0;
    unsigned field_4;
    void* field_8;
    void* field_c;
    void* field_10;
};

static_assert(offsetof(Class_008A72AC, field_0) == 0x0);
static_assert(offsetof(Class_008A72AC, field_4) == 0x4);
static_assert(offsetof(Class_008A72AC, field_8) == 0x8);
static_assert(offsetof(Class_008A72AC, field_c) == 0xc);
static_assert(offsetof(Class_008A72AC, field_10) == 0x10);

}  // namespace nfs::message
