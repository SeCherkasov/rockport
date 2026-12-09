#pragma once

#include "game/memory/pools/published_pool_slot.h"

namespace nfs::render {

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern memory::SlotPool* renderModelPool __asm__("renderModelPool");
extern memory::SlotPool* renderTexturePackPool __asm__("renderTexturePackPool");
extern memory::SlotPool* renderEmitterPool __asm__("renderEmitterPool");
extern memory::SlotPool* renderEmitterGroupPool __asm__("renderEmitterGroupPool");
#endif
}  // namespace detail

inline __attribute__((always_inline)) memory::SlotPool*& ModelPoolSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::renderModelPool;
#else
    return *reinterpret_cast<memory::SlotPool**>(0x00915fb4u);
#endif
}
inline constexpr memory::PublishedPoolSlot<&ModelPoolSlot> kModelPool{};

inline __attribute__((always_inline)) memory::SlotPool*& TexturePackPoolSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::renderTexturePackPool;
#else
    return *reinterpret_cast<memory::SlotPool**>(0x00916044u);
#endif
}
inline constexpr memory::PublishedPoolSlot<&TexturePackPoolSlot> kTexturePackPool{};

inline __attribute__((always_inline)) memory::SlotPool*& EmitterPoolSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::renderEmitterPool;
#else
    return *reinterpret_cast<memory::SlotPool**>(0x00916064u);
#endif
}
inline constexpr memory::PublishedPoolSlot<&EmitterPoolSlot> kEmitterPool{};

inline __attribute__((always_inline)) memory::SlotPool*& EmitterGroupPoolSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::renderEmitterGroupPool;
#else
    return *reinterpret_cast<memory::SlotPool**>(0x00916068u);
#endif
}
inline constexpr memory::PublishedPoolSlot<&EmitterGroupPoolSlot> kEmitterGroupPool{};

// Storage for mesh submissions, animated texture slots and particle emitters.
class RenderPools final {
public:
    static void OpenDrawPools();
    static memory::SlotPool* OpenEmitterPools();
    static void RetainEmitterPages();
    static void ReclaimEmitterPages();
};
}  // namespace nfs::render
