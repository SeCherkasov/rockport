#pragma once

#include "core/original.h"

namespace nfs::array {
template <unsigned Stride>
unsigned* NFS_THISCALL RemoveIndexed(void* self, unsigned value, unsigned index);
}  // namespace nfs::array
