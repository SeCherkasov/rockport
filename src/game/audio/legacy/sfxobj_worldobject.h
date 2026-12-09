#pragma once

#include <cstddef>

namespace nfs::audio {

// SFXObj_WorldObject, as its methods read it. Offsets are from the bodies
// at 0x004E0D90, 0x004F10E0; the size is not known (no constructor read).
struct SFXObj_WorldObject {
    unsigned char pad_0[0x28];
    void* field_28;
    unsigned char pad_2c[0x14];
    void* field_40;
};
static_assert(offsetof(SFXObj_WorldObject, field_28) == 0x28);
static_assert(offsetof(SFXObj_WorldObject, field_40) == 0x40);

}  // namespace nfs::audio
