#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs {

struct IntroSceneGateStorage {
    std::uint32_t blocked;
    std::uint8_t unk_04[16];
};
static_assert(sizeof(IntroSceneGateStorage) == 0x14);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern IntroSceneGateStorage introSceneGateStorage __asm__("introSceneGateStorage");
#endif

inline const volatile std::uint32_t& IntroSceneGate() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<const volatile std::uint32_t*>(0x009260c0u);
#else
    return introSceneGateStorage.blocked;
#endif
}

}  // namespace nfs
