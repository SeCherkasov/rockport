#pragma once

#include <cstddef>

namespace nfs::frontend {

// VOScreenPosHoriz, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct VOScreenPosHoriz {
    unsigned char pad_0[0x2a];
    unsigned char field_2a;
    unsigned char pad_2b[0x59];
    unsigned field_84;
};
static_assert(offsetof(VOScreenPosHoriz, field_2a) == 0x2a);
static_assert(offsetof(VOScreenPosHoriz, field_84) == 0x84);

}  // namespace nfs::frontend
