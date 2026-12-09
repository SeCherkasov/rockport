#pragma once

#include <cstddef>

namespace nfs::init {

// The class whose vtable is at 0x008A6AF8, as its methods read it: the body
// at 0x00621910 stores it at +0x00 (at 0x0062191D); the body at 0x00621930
// stores it at +0x00 (at 0x00621935); its slots hold 0x0062C0D0. Offsets are
// from the bodies at 0x00621910, 0x00621930; the size is not known (no
// allocation site read).
struct Class_008A6AF8 {
    unsigned field_0;
    unsigned field_4;
    void* field_8;
};

static_assert(offsetof(Class_008A6AF8, field_0) == 0x0);
static_assert(offsetof(Class_008A6AF8, field_4) == 0x4);
static_assert(offsetof(Class_008A6AF8, field_8) == 0x8);

}  // namespace nfs::init
