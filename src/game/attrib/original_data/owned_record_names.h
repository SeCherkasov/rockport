#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char gameplayCoreVaultName[] __asm__("gameplayCoreVaultName");
extern unsigned char gameplayManagerTransientPoolName[] __asm__("gameplayManagerTransientPoolName");
extern unsigned char frontEndAttributeChunkBaseTable[] __asm__("frontEndAttributeChunkBaseTable");
extern unsigned char carPartsAttributeName[] __asm__("carPartsAttributeName");
}  // namespace raw

namespace at {
inline constexpr unsigned gameplayCoreVaultName = 0x008A3A7Cu;
inline constexpr unsigned gameplayManagerTransientPoolName = 0x008A3AD0u;
inline constexpr unsigned frontEndAttributeChunkBaseTable = 0x008A8998u;
inline constexpr unsigned carPartsAttributeName = 0x008A1584u;
}  // namespace at

}  // namespace nfs::copy
