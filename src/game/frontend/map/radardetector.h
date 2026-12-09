#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/dial_numeric.h"
#else

#include <cstddef>

namespace nfs::frontend {

// RadarDetector, as its methods read it from the object base (its
// constructor 0x0059CC30 stores the vtable 0x008A1F3C at +0x0 and 0x008A1F2C
// at +0x30). Offsets are from the body at 0x00566170; the size is not known
// (no allocation site read).
struct RadarDetector {
    unsigned char pad_0[0x38];
    void* field_38;
    void* field_3c;
    void* field_40;
    void* field_44;
    void* field_48;
    void* field_4c;
    void* field_50;
    float field_54;
    float field_58;
    int field_5c;
    unsigned char pad_60[0x4];
    unsigned char field_64;
    unsigned char field_65;
};

static_assert(offsetof(RadarDetector, field_38) == 0x38);
static_assert(offsetof(RadarDetector, field_3c) == 0x3c);
static_assert(offsetof(RadarDetector, field_40) == 0x40);
static_assert(offsetof(RadarDetector, field_44) == 0x44);
static_assert(offsetof(RadarDetector, field_48) == 0x48);
static_assert(offsetof(RadarDetector, field_4c) == 0x4c);
static_assert(offsetof(RadarDetector, field_50) == 0x50);
static_assert(offsetof(RadarDetector, field_54) == 0x54);
static_assert(offsetof(RadarDetector, field_58) == 0x58);
static_assert(offsetof(RadarDetector, field_5c) == 0x5c);
static_assert(offsetof(RadarDetector, field_64) == 0x64);
static_assert(offsetof(RadarDetector, field_65) == 0x65);

}  // namespace nfs::frontend

#endif
