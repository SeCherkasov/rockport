#pragma once

#include "core/original.h"
#include "game/string/shared_string_pool.h"

namespace nfs::memory {

// Compatibility entry for the original thiscall initialization boundary.
void NFS_THISCALL bSharedStringPool_Init(void* pool, unsigned byteCount);

}  // namespace nfs::memory
