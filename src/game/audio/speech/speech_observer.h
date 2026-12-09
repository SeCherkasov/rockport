#pragma once

#include <cstddef>

namespace nfs::audio {

// Speech::Observer, as its methods read it. Offsets are from the bodies at
// 0x007131C0; the size is not known (no constructor read).
struct Speech_Observer {
    unsigned char pad_0[0x18];
    unsigned char* field_18;
    unsigned char pad_1c[0x8];
    int field_24;
};
static_assert(offsetof(Speech_Observer, field_18) == 0x18);
static_assert(offsetof(Speech_Observer, field_24) == 0x24);

}  // namespace nfs::audio
