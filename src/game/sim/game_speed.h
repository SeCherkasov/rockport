#pragma once

#include <cstdint>

namespace nfs::sim {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern float gameSpeedOverride __asm__("gameSpeedOverride");
#endif

void SetGameSpeedPercent(float& overrideValue, int percent, float scale);

inline float& GameSpeedOverride() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return gameSpeedOverride;
#else
    return (*reinterpret_cast<float*>(0x00901B1Cu));
#endif
}

}  // namespace nfs::sim
