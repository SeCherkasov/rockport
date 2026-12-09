#pragma once

#include <cstddef>

namespace nfs::array {

// The class whose vtable is at 0x008AA098, as its methods read it. Read from
// the original: 0x0067E800 stores it at +0x00 (0x0067E81D). Offsets are from
// the bodies at 0x0067E800; the size is not known.
struct Class_008AA098 {
    unsigned field_0;
    void* field_4;
    unsigned field_8;
};
static_assert(offsetof(Class_008AA098, field_0) == 0x0);
static_assert(offsetof(Class_008AA098, field_4) == 0x4);
static_assert(offsetof(Class_008AA098, field_8) == 0x8);

}  // namespace nfs::array
