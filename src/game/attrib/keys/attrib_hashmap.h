#pragma once

#include <cstddef>

namespace nfs::attrib {

// Attrib::HashMap, as its methods read it. Offsets are from the bodies at
// 0x00453B00; the size is not known.
struct Attrib_HashMap {
    unsigned char* field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned char pad_c[0x2];
    unsigned short field_e;
};
static_assert(offsetof(Attrib_HashMap, field_0) == 0x0);
static_assert(offsetof(Attrib_HashMap, field_4) == 0x4);
static_assert(offsetof(Attrib_HashMap, field_8) == 0x8);
static_assert(offsetof(Attrib_HashMap, field_e) == 0xe);

}  // namespace nfs::attrib
