#pragma once

#include <cstddef>

namespace nfs::stl {

// UTL::COM::Object::_IList, as its methods read it. Offsets are from the
// bodies at 0x005D8660; the size is not known.
struct UTL_COM_Object__IList {
    unsigned char pad_0[0xc];
    unsigned field_c;
};
static_assert(offsetof(UTL_COM_Object__IList, field_c) == 0xc);

}  // namespace nfs::stl
