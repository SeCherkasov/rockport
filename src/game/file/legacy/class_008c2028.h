#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C2028, as its methods read it. The
// table is stored at +0x0 by 0x007EE70B. 0x007EE73D, 0x007EECDB are in its
// slots. Offsets are from the bodies at 0x007EECDB; the size is not known
// (no allocation read).
struct Class_008C2028 {
    unsigned char pad_0[0x11];
    unsigned char field_11;
};
static_assert(offsetof(Class_008C2028, field_11) == 0x11);

}  // namespace nfs::file
