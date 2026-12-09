#pragma once

#include "core/original.h"

namespace nfs::math {

// 0x006533B0: ECX descriptor, one raw binary32 stack word, RET 4.
// Endpoints load binary32; interpolation returns its unrounded ST(0).
long double NFS_THISCALL TableGetValue_6533b0(const void* table, float key);
using TableGetValueFn = decltype(TableGetValue_6533b0);

}  // namespace nfs::math
