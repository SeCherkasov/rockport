#pragma once

#include <cstddef>

namespace nfs::array {

// The class whose vtable is at 0x008916D8, as its methods read it. The
// table is tied to the class: the constructor 0x0042E1B0 stores it (at
// 0x0042E1B6). The other bodies get `this` passed on from those; each link
// is checked against the original. Offsets are from the bodies at
// 0x0042E1B0, 0x0042E1E0; the size is not known (no allocation read).
struct Class_008916D8 {
    unsigned field_0;
    void* field_4;
};
static_assert(offsetof(Class_008916D8, field_0) == 0x0);
static_assert(offsetof(Class_008916D8, field_4) == 0x4);

}  // namespace nfs::array
