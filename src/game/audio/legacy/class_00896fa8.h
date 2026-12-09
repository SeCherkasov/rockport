#pragma once

#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x00896FA8, as its methods read it. Offsets
// are from the bodies at 0x004AFA50; the size is not known (no constructor
// read).
struct Class_00896FA8 {
    unsigned char pad_0[0x34];
    void* field_34;
    unsigned char pad_38[0xec];
    unsigned char field_124;
};
static_assert(offsetof(Class_00896FA8, field_34) == 0x34);
static_assert(offsetof(Class_00896FA8, field_124) == 0x124);

}  // namespace nfs::audio
