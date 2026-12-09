#pragma once

#include "core/original_data/copy.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern NFS_COPY_READONLY Rdata_00890FC0 soundAIFactoryName __asm__("soundAIFactoryName");

namespace raw {
extern unsigned char soundAIFactoryName[] __asm__("soundAIFactoryName");
}  // namespace raw

namespace at {
inline constexpr unsigned soundAIFactoryName = 0x00890FC0u;
}  // namespace at

}  // namespace nfs::copy
