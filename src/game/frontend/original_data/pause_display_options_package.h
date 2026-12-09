#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char pausePcDisplayOptionsPackageName[28] __asm__("pausePcDisplayOptionsPackageName");

namespace raw {
extern unsigned char pausePcDisplayOptionsPackageName[] __asm__("pausePcDisplayOptionsPackageName");
}  // namespace raw

namespace at {
inline constexpr unsigned pausePcDisplayOptionsPackageName = 0x0089718cu;
}  // namespace at

}  // namespace nfs::copy
