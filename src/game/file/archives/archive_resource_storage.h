#pragma once

#include "game/memory/pools/published_pool_slot.h"

namespace nfs::file {

struct __attribute__((may_alias)) TextureEntry;
static_assert(sizeof(TextureEntry*) == 4);

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern memory::SlotPool* streamingPackPool __asm__("streamingPackPool");
extern TextureEntry* defaultTextureEntry __asm__("defaultTextureEntry");
#endif
}  // namespace detail

inline __attribute__((always_inline)) memory::SlotPool*& StreamingPackPoolSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::streamingPackPool;
#else
    return *reinterpret_cast<memory::SlotPool**>(0x00915fb0u);
#endif
}

inline constexpr memory::PublishedPoolSlot<&StreamingPackPoolSlot> kStreamingPackPool{};

inline __attribute__((always_inline)) TextureEntry*& DefaultTextureEntrySlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::defaultTextureEntry;
#else
    return *reinterpret_cast<TextureEntry**>(0x00916040u);
#endif
}

}  // namespace nfs::file
