#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089CCB8, as its methods read it. The
// table: the constructor 0x005263B0 stores it at +0x0 (0x005263B6); its
// slot 1 is 0x00526360. Offsets are from the body at 0x005263B0; the size
// is not known.
struct Class_0089CCB8 {
    unsigned field_0;
};
static_assert(offsetof(Class_0089CCB8, field_0) == 0x0);

}  // namespace nfs::frontend
