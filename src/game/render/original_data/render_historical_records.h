#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY NfsCodePtr meshBufferDispatch[1] __asm__("meshBufferDispatch");

extern NFS_COPY_READONLY char fixedNoEnvironmentCarTechnique[20] __asm__("fixedNoEnvironmentCarTechnique");

extern NFS_COPY_READONLY char lightMaterialPlatformInfoPoolName[32] __asm__("lightMaterialPlatformInfoPoolName");

namespace raw {
extern unsigned char meshBufferDispatch[] __asm__("meshBufferDispatch");
extern unsigned char fixedNoEnvironmentCarTechnique[] __asm__("fixedNoEnvironmentCarTechnique");
extern unsigned char lightMaterialPlatformInfoPoolName[] __asm__("lightMaterialPlatformInfoPoolName");
}  // namespace raw

namespace at {
inline constexpr unsigned meshBufferDispatch = 0x008afb74u;
inline constexpr unsigned fixedNoEnvironmentCarTechnique = 0x008afb60u;
inline constexpr unsigned lightMaterialPlatformInfoPoolName = 0x008ae834u;
}  // namespace at

}  // namespace nfs::copy
