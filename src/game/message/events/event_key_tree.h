#pragma once

#include <cstdint>

namespace nfs::message::event_keys {

inline constexpr unsigned SlotCount = 161;
inline constexpr unsigned NotFound = SlotCount;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const std::uint32_t kTree[SlotCount];
#endif

// The tree is stored in heap order so its node indices also select callbacks.
inline unsigned FindSlot(std::uint32_t identifier) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto* const keys = kTree;
#else
    const auto* const keys = reinterpret_cast<const std::uint32_t*>(0x008A5418u);
#endif
    unsigned slot = 0;
    do {
        const std::uint32_t key = keys[slot];
        if (key == identifier) return slot;
        slot = 2u * slot + (key < identifier ? 2u : 1u);
    } while (slot < SlotCount);
    return NotFound;
}

}  // namespace nfs::message::event_keys
