#pragma once

#include <cstddef>

namespace nfs::message {

// The class whose vtable is at 0x008A6A5C, as its methods read it: the body
// at 0x00621570 stores it at +0x00 (at 0x0062157D); the body at 0x00621590
// stores it at +0x00 (at 0x00621595); its slots hold 0x0062BC20. Offsets are
// from the bodies at 0x00621570, 0x00621590; the size is not known (no
// allocation site read).
struct Class_008A6A5C {
    unsigned field_0;
    unsigned field_4;
    void* field_8;
};

static_assert(offsetof(Class_008A6A5C, field_0) == 0x0);
static_assert(offsetof(Class_008A6A5C, field_4) == 0x4);
static_assert(offsetof(Class_008A6A5C, field_8) == 0x8);

}  // namespace nfs::message
