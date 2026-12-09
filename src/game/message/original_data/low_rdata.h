#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char jackKnifeEventName[12] __asm__("jackKnifeEventName");

namespace raw {
extern unsigned char jackKnifeEventName[] __asm__("jackKnifeEventName");
}  // namespace raw

namespace at {
inline constexpr unsigned jackKnifeEventName = 0x00890D48u;
}  // namespace at

}  // namespace nfs::copy
