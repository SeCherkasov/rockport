#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B75B0, as its methods read it. The
// table is tied to the class: it holds 0x007AA8B0 in its slots. The other
// bodies get `this` passed on from those; each link is checked against the
// original. Offsets are from the bodies at 0x007AA880; the size is not
// known (no allocation read). The words at +0x4C are read with different
// types and stay At<> in the bodies.
struct Class_008B75B0 {
    unsigned field_0;
};
static_assert(offsetof(Class_008B75B0, field_0) == 0x0);

}  // namespace nfs::frontend
