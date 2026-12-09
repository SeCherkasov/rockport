#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C2038, as its methods read it, from the
// pointer to the table. The table is proven by the bodies: 0x007EE7AA is a
// slot of the table. Offsets are from the body at 0x007EE7AA; the size is not
// known.
struct Class_008C2038 {
    unsigned char pad_0[0x11];
    unsigned char field_11;
};
static_assert(offsetof(Class_008C2038, field_11) == 0x11);

}  // namespace nfs::file
