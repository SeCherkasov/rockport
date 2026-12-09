#pragma once

#include "core/original.h"

namespace nfs::ai {

// Shared AI action table gate. The receiver register is unused; since is
// an absolute simulation timestamp, consumed after reading the current clock.
bool NFS_STDCALL HasElapsedTwoSeconds(float since);

}  // namespace nfs::ai
