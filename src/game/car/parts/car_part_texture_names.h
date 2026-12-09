#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern NFS_COPY_READONLY Rdata_008B4904 carbonFibreMaterialName __asm__("carbonFibreMaterialName");
extern NFS_COPY_READONLY Rdata_008B4D94 brakeCaliperPartName __asm__("brakeCaliperPartName");
extern NFS_COPY_READONLY Rdata_008B5024 wheelTextureSuffix __asm__("wheelTextureSuffix");
extern NFS_COPY_READONLY Rdata_008B5064 wheelInnerMaskTextureSuffix __asm__("wheelInnerMaskTextureSuffix");

namespace raw {
extern unsigned char carbonFibreMaterialName[] __asm__("carbonFibreMaterialName");
extern unsigned char brakeCaliperPartName[] __asm__("brakeCaliperPartName");
extern unsigned char wheelTextureSuffix[] __asm__("wheelTextureSuffix");
extern unsigned char wheelInnerMaskTextureSuffix[] __asm__("wheelInnerMaskTextureSuffix");
}

namespace at {
inline constexpr unsigned carbonFibreMaterialName = 0x008B4904u;
inline constexpr unsigned brakeCaliperPartName = 0x008B4D94u;
inline constexpr unsigned wheelTextureSuffix = 0x008B5024u;
inline constexpr unsigned wheelInnerMaskTextureSuffix = 0x008B5064u;
}

}  // namespace nfs::copy
