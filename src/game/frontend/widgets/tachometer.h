#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/tach_numeric.h"
#else

#include <cstddef>

namespace nfs::frontend {

// Tachometer, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
// The constructor 0x0059E9D0 stores its vtable at +0x0.
struct Tachometer {
    unsigned char pad_0[0x40];
    void* field_40;
    unsigned char pad_44[0x4];
    void* field_48;
    void* field_4c;
    unsigned char pad_50[0x4];
    float field_54;
    union { float redlineRpm; unsigned redlineRpmWord; };
    union { float scaleRpm; unsigned scaleRpmWord; };
    int field_60;
    unsigned char field_64;
    unsigned char field_65;
    unsigned char pad_66[0x2];
    int field_68;
    unsigned char field_6c;
    unsigned char pad_6d[0x3];
    float field_70;
};
static_assert(offsetof(Tachometer, field_40) == 0x40);
static_assert(offsetof(Tachometer, field_48) == 0x48);
static_assert(offsetof(Tachometer, field_4c) == 0x4c);
static_assert(offsetof(Tachometer, field_54) == 0x54);
static_assert(offsetof(Tachometer, redlineRpm) == 0x58);
static_assert(offsetof(Tachometer, scaleRpm) == 0x5c);
static_assert(offsetof(Tachometer, field_60) == 0x60);
static_assert(offsetof(Tachometer, field_64) == 0x64);
static_assert(offsetof(Tachometer, field_65) == 0x65);
static_assert(offsetof(Tachometer, field_68) == 0x68);
static_assert(offsetof(Tachometer, field_6c) == 0x6c);
static_assert(offsetof(Tachometer, field_70) == 0x70);

}  // namespace nfs::frontend

#endif
