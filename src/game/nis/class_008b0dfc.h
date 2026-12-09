#pragma once

#include <cstddef>

namespace nfs::nis {

// Class_008B0DFC: the object whose table at +0 is 0x008B0DFC; 0x006F7520 is
// one of its slots. Offsets are from the bodies at 0x006F7520. The size is
// not known (no allocation read). A field is declared only where every body
// reads it as one type; the rest stay At<>.
struct Class_008B0DFC {
    unsigned char pad_0[0x368];
    unsigned field_368;
};
static_assert(offsetof(Class_008B0DFC, field_368) == 0x368);

}  // namespace nfs::nis
