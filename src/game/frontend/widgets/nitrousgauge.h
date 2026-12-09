#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/indicator_numeric.h"
#else

#include <cstddef>

namespace nfs::frontend {

// NitrousGauge, as its methods read it. The constructor at 0x0059E260
// plants the table 0x008A20C4 at +0x00 and 0x008A20BC at +0x30; a method
// reached through the second table is entered with `this` at +0x30.
// Offsets are from the bodies at 0x00568330 and 0x005683A0; the size is
// not known (no allocation site read).
struct NitrousGauge {
    unsigned char pad_0[0x10];
    const char* field_10;
    unsigned char pad_14[0x24];
    float field_38;
    void* field_3c;
    void* field_40;
};

static_assert(offsetof(NitrousGauge, field_10) == 0x10);
static_assert(offsetof(NitrousGauge, field_38) == 0x38);
static_assert(offsetof(NitrousGauge, field_3c) == 0x3c);
static_assert(offsetof(NitrousGauge, field_40) == 0x40);

}  // namespace nfs::frontend

#endif
