#pragma once

#include "core/original.h"

namespace nfs::frontend {
// Alternate selects an icon only through its low byte.
unsigned NFS_STDCALL MilestoneIconHash(unsigned key, int alternate);
}  // namespace nfs::frontend
