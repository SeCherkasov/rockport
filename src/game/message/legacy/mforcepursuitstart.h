#pragma once

#include <cstddef>

namespace nfs::message {

// MForcePursuitStart, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct MForcePursuitStart {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
};
static_assert(offsetof(MForcePursuitStart, field_0) == 0x0);
static_assert(offsetof(MForcePursuitStart, field_4) == 0x4);
static_assert(offsetof(MForcePursuitStart, field_8) == 0x8);
static_assert(offsetof(MForcePursuitStart, field_c) == 0xc);
static_assert(offsetof(MForcePursuitStart, field_10) == 0x10);

}  // namespace nfs::message
