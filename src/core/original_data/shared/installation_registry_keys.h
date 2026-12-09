#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char installationRegistrySubkey[48] __asm__("installationRegistrySubkey");

extern NFS_COPY_READONLY char installationVersionValueName[8] __asm__("installationVersionValueName");

namespace raw {
extern unsigned char installationRegistrySubkey[] __asm__("installationRegistrySubkey");
extern unsigned char installationVersionValueName[] __asm__("installationVersionValueName");
}  // namespace raw

namespace at {
inline constexpr unsigned installationRegistrySubkey = 0x008aeb7cu;
inline constexpr unsigned installationVersionValueName = 0x008aeb74u;
}  // namespace at

}  // namespace nfs::copy
