#pragma once

#include "core/original.h"

// Compatibility entry for native DWORD-array erase bindings and existing
// callers. The owned algorithm is Array::EraseRange in policy_array.h.

namespace nfs::array {

unsigned* NFS_THISCALL __attribute__((force_align_arg_pointer))
EraseRange(void* self, unsigned* first, unsigned* last);

}  // namespace nfs::array
