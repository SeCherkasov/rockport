#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

// Storage for the 32-bit PAINTSTRUCT passed to BeginPaint and EndPaint.
using WindowPaintStorage = unsigned char[64];
extern WindowPaintStorage windowPaintStorage __asm__("windowPaintStorage");

inline unsigned WindowPaintStorageAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_00988574, 4);
#else
    return NFS_ADDR(windowPaintStorage);
#endif
}

}  // namespace nfs::frontend
