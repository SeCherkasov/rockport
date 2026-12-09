#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char europeanRegionSuffix[4] __asm__("europeanRegionSuffix");

extern NFS_COPY_READONLY char underscoreSeparator[4] __asm__("underscoreSeparator");
extern NFS_COPY_READONLY char singleLetterR[4] __asm__("singleLetterR");

namespace raw {
extern unsigned char europeanRegionSuffix[] __asm__("europeanRegionSuffix");
extern unsigned char underscoreSeparator[] __asm__("underscoreSeparator");
extern unsigned char singleLetterR[] __asm__("singleLetterR");
}  // namespace raw

namespace at {
inline constexpr unsigned europeanRegionSuffix = 0x008b46d8u;
inline constexpr unsigned underscoreSeparator = 0x008b4c34u;
inline constexpr unsigned singleLetterR = 0x008b68dcu;
}  // namespace at

}  // namespace nfs::copy
