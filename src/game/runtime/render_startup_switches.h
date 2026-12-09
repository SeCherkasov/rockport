#pragma once

#include <cstddef>

namespace nfs::game {

struct RenderStartupSwitches {
    char disableShaderTechniques[4];
    char forceAdapterSelection[4];
};
static_assert(sizeof(RenderStartupSwitches) == 8);
static_assert(offsetof(RenderStartupSwitches, forceAdapterSelection) == 4);
extern const RenderStartupSwitches renderStartupSwitches
    __asm__("renderStartupSwitches");

inline const RenderStartupSwitches& StartupSwitches() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<const RenderStartupSwitches*>(0x008AF5C4u);
#else
    return renderStartupSwitches;
#endif
}

}  // namespace nfs::game
