#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char carPartModelPoolName[20] __asm__("carPartModelPoolName");

extern NFS_COPY_READONLY char carVariantHashSuffix[4] __asm__("carVariantHashSuffix");
extern NFS_COPY_READONLY char carVinylMaskSuffix[8] __asm__("carVinylMaskSuffix");

namespace raw {
extern unsigned char carPartModelPoolName[] __asm__("carPartModelPoolName");
extern unsigned char carVariantHashSuffix[] __asm__("carVariantHashSuffix");
extern unsigned char carVinylMaskSuffix[] __asm__("carVinylMaskSuffix");
}  // namespace raw

namespace at {
inline constexpr unsigned carPartModelPoolName = 0x008b48c4u;
inline constexpr unsigned carVariantHashSuffix = 0x008b4940u;
inline constexpr unsigned carVinylMaskSuffix = 0x008b4c2cu;
}  // namespace at

}  // namespace nfs::copy
