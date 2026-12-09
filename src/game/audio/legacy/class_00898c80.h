#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00898C80, as its methods read it. Offsets
// are from the bodies at 0x004E55E0; the size is not known (no constructor
// read).
struct Class_00898C80 {
    unsigned char pad_0[0x1c];
    void* field_1c;
    void* field_20;
    unsigned char pad_24[0x14];
    unsigned char field_38;
    unsigned char pad_39[0x17];
    unsigned field_50;
    unsigned field_54;
    unsigned field_58;
    unsigned char pad_5c[0x4];
    unsigned field_60;
    float field_64;
    float field_68;
    unsigned char pad_6c[0x4];
    unsigned field_70;
};
static_assert(offsetof(Class_00898C80, field_1c) == 0x1c);
static_assert(offsetof(Class_00898C80, field_20) == 0x20);
static_assert(offsetof(Class_00898C80, field_38) == 0x38);
static_assert(offsetof(Class_00898C80, field_50) == 0x50);
static_assert(offsetof(Class_00898C80, field_54) == 0x54);
static_assert(offsetof(Class_00898C80, field_58) == 0x58);
static_assert(offsetof(Class_00898C80, field_60) == 0x60);
static_assert(offsetof(Class_00898C80, field_64) == 0x64);
static_assert(offsetof(Class_00898C80, field_68) == 0x68);
static_assert(offsetof(Class_00898C80, field_70) == 0x70);

}  // namespace nfs::audio
