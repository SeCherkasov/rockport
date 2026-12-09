#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern NFS_COPY_READONLY Rdata_008B00C0 defaultAlphaMaterial __asm__("defaultAlphaMaterial");

namespace raw {
extern unsigned char defaultAlphaMaterial[] __asm__("defaultAlphaMaterial");
}

namespace at {
inline constexpr unsigned defaultAlphaMaterial = 0x008B00C0u;
}

}  // namespace nfs::copy
