#pragma once

#include <cstddef>

namespace nfs::ai {

// The class whose vtable is at 0x008922B8, as its methods read it. The
// table is tied to the class: it holds 0x00409340, 0x00409550 and
// 0x004333F0 in its slots. The other bodies get `this` passed on from
// those; each link is checked against the original. Offsets are from the
// bodies at 0x00409340, 0x00409550, 0x004333F0; the size is not known (no
// allocation read).
struct Class_008922B8 {
    unsigned char pad_0[0x758];
    void* field_758;
    float field_75c;
};
static_assert(offsetof(Class_008922B8, field_758) == 0x758);
static_assert(offsetof(Class_008922B8, field_75c) == 0x75c);

}  // namespace nfs::ai
