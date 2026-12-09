#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00898BBC, as its methods read it. Offsets
// are from the bodies at 0x004E3210; the size is not known (no constructor
// read).
struct Class_00898BBC {
    unsigned char pad_0[0x4];
    void* field_4;
    unsigned char pad_8[0x30];
    void* field_38;
    int field_3c;
    int field_40;
    void* field_44;
    unsigned char pad_48[0x14];
    unsigned char* field_5c;
};
static_assert(offsetof(Class_00898BBC, field_4) == 0x4);
static_assert(offsetof(Class_00898BBC, field_38) == 0x38);
static_assert(offsetof(Class_00898BBC, field_3c) == 0x3c);
static_assert(offsetof(Class_00898BBC, field_40) == 0x40);
static_assert(offsetof(Class_00898BBC, field_44) == 0x44);
static_assert(offsetof(Class_00898BBC, field_5c) == 0x5c);

}  // namespace nfs::audio
