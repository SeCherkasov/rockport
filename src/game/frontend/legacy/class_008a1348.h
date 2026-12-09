#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A1348, as its methods read it. Read from
// the original: 0x00588120 stores it at +0x00 (0x00588130). Offsets are from
// the bodies at 0x00588120; the size is not known.
struct Class_008A1348 {
    unsigned field_0;
    unsigned char pad_4[0x8];
    void* field_c;
    unsigned field_10;
};
static_assert(offsetof(Class_008A1348, field_0) == 0x0);
static_assert(offsetof(Class_008A1348, field_c) == 0xc);
static_assert(offsetof(Class_008A1348, field_10) == 0x10);

}  // namespace nfs::frontend
