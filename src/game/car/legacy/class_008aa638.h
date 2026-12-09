#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// The class whose vtable is at 0x008AA638, as its methods read it. The
// table is tied to the class: it holds 0x0067B650 in its slots. The other
// bodies get `this` passed on from those; each link is checked against the
// original. Offsets are from the bodies at 0x0067B650; the size is not
// known (no allocation read). The words at +0xD8 are read with different
// types and stay At<> in the bodies.
struct Class_008AA638 {
    unsigned char pad_0[0x1c];
    unsigned char field_1c;
    unsigned char pad_1d[0x3f];
    void* field_5c;
    unsigned char pad_60[0x80];
    void* field_e0;
    unsigned char pad_e4[0x1];
    unsigned char field_e5;
    unsigned char pad_e6[0x2];
    void* field_e8;
    void* field_ec;

    // Existing table identity and thiscall0/void contract; class name unknown.
    static void NFS_THISCALL Shutdown(void* self);
};
static_assert(offsetof(Class_008AA638, field_1c) == 0x1c);
static_assert(offsetof(Class_008AA638, field_5c) == 0x5c);
static_assert(offsetof(Class_008AA638, field_e0) == 0xe0);
static_assert(offsetof(Class_008AA638, field_e5) == 0xe5);
static_assert(offsetof(Class_008AA638, field_e8) == 0xe8);
static_assert(offsetof(Class_008AA638, field_ec) == 0xec);

}  // namespace nfs::car
