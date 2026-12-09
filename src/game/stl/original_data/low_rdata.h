#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char stlPoolTag[4] __asm__("stlPoolTag");

namespace raw {
extern unsigned char stlPoolTag[] __asm__("stlPoolTag");
}  // namespace raw

namespace at {
inline constexpr unsigned stlPoolTag = 0x00890F10u;
}  // namespace at

}  // namespace nfs::copy
