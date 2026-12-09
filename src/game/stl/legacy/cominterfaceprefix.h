#pragma once

#include <cstddef>

namespace nfs::stl {

// The interface prefix loaded by 0x00670820 and 0x006FBF80/0x006FC060:
// the first word supplies virtual slots, and +4 supplies the COM list passed
// to Find_5D59F0. This does not identify a concrete interface implementation.
struct COMInterfacePrefix {
    void** vtable;
    void* list;
};
static_assert(offsetof(COMInterfacePrefix, vtable) == 0);
static_assert(offsetof(COMInterfacePrefix, list) == 4);

}  // namespace nfs::stl
