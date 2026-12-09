#pragma once

#include <cstddef>

namespace nfs::array {

// The class whose vtable is at 0x00890C10, as its methods read it. The
// table is stored at +0x0 by 0x00404F80, 0x00410AF0. Offsets are from the
// bodies at 0x00410AF0; the size is not known (no allocation read).
struct Class_00890C10 {
    unsigned field_0;
    unsigned char field_4;
};
static_assert(offsetof(Class_00890C10, field_0) == 0x0);
static_assert(offsetof(Class_00890C10, field_4) == 0x4);

}  // namespace nfs::array
