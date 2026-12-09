#pragma once
#include "core/original.h"

namespace nfs::frontend {

// Empty cleanup callback for the four-byte records initialized by Blank_565fb0.
void NFS_THISCALL DestroyBlankRecord(void* storage);

}  // namespace nfs::frontend
