#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/dial_numeric.h"
#else

#include <cstddef>

namespace nfs::frontend {

// ShiftUpdater, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
// The constructor 0x005A0C60 stores its vtable at +0x0.
struct ShiftUpdater {
    unsigned char pad_0[0x38];
    void* field_38;
    void* field_3c;
    void* field_40;
    void* field_44;
    void* field_48;
    int field_4c;
    int field_50;
    int field_54;
    int field_58;
    unsigned char field_5c;
    unsigned char pad_5d[0x3];
    float field_60;
};
static_assert(offsetof(ShiftUpdater, field_38) == 0x38);
static_assert(offsetof(ShiftUpdater, field_3c) == 0x3c);
static_assert(offsetof(ShiftUpdater, field_40) == 0x40);
static_assert(offsetof(ShiftUpdater, field_44) == 0x44);
static_assert(offsetof(ShiftUpdater, field_48) == 0x48);
static_assert(offsetof(ShiftUpdater, field_4c) == 0x4c);
static_assert(offsetof(ShiftUpdater, field_50) == 0x50);
static_assert(offsetof(ShiftUpdater, field_54) == 0x54);
static_assert(offsetof(ShiftUpdater, field_58) == 0x58);
static_assert(offsetof(ShiftUpdater, field_5c) == 0x5c);
static_assert(offsetof(ShiftUpdater, field_60) == 0x60);

}  // namespace nfs::frontend

#endif
