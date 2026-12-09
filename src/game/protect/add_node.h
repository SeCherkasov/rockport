#pragma once

#include "core/original.h"

namespace nfs::protect {

// The original receiver is unused; the stack word is the node key.
void NFS_THISCALL AddNode(void* unused, unsigned key);

}  // namespace nfs::protect
