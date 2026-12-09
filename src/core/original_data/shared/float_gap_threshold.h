#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float sharedFloatGapThreshold __asm__("sharedFloatGapThreshold");

namespace raw {
extern unsigned char sharedFloatGapThreshold[] __asm__("sharedFloatGapThreshold");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedFloatGapThreshold = 0x008A53BCu;
}  // namespace at

}  // namespace nfs::copy
