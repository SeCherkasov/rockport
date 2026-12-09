#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089DBC4, as its methods read it. Read from
// the original: 0x00534540 stores it at +0x00 (0x00534558). Offsets are from
// the bodies at 0x00534540; the size is not known.
struct Class_0089DBC4 {
    unsigned field_0;
};
static_assert(offsetof(Class_0089DBC4, field_0) == 0x0);

}  // namespace nfs::frontend
