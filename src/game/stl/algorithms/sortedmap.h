#pragma once

#include "core/original.h"

namespace nfs::stl {

// 0x005D59F0: ECX is the list; the unsigned key is one stack word.
// Returns the matching value pointer or zero in EAX, ret 4; no x87 result.
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);

// Registry insertion and removal retain their physical return values. Most
// interface owners discard the result; their entries must not change its ABI.
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
void* NFS_THISCALL SortedRemoveValue8(void* self, const void* value);

}  // namespace nfs::stl
