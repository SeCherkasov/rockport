#pragma once

#include "game/containers/pair_array.h"

namespace nfs::sim {

// Bound-interface IDs map to the complete simulable (679720). The fixed
// allocator (679A00) returns the array immediately after the descriptor.
struct BoundInterfaceRegistryStorage {
    static constexpr unsigned kCapacity = 160;

    array::pairs::PairVec descriptor;
    unsigned inlineWords[kCapacity * 2];
};
static_assert(offsetof(BoundInterfaceRegistryStorage, descriptor) == 0);
static_assert(offsetof(BoundInterfaceRegistryStorage, inlineWords) == 0x10);
static_assert(sizeof(BoundInterfaceRegistryStorage) == 0x510);
static_assert(alignof(BoundInterfaceRegistryStorage) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern BoundInterfaceRegistryStorage boundInterfaceRegistryStorage
    __asm__("boundInterfaceRegistryStorage");
#endif

[[gnu::always_inline]] inline array::pairs::PairVec& BoundInterfaceRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return boundInterfaceRegistryStorage.descriptor;
#else
    return *reinterpret_cast<array::pairs::PairVec*>(0x0092feb0u);
#endif
}

[[gnu::always_inline]] inline unsigned ReadBoundInterfaceCount() {
    const volatile auto& registry = BoundInterfaceRegistry();
    return static_cast<unsigned>(registry.count);
}

[[gnu::always_inline]] inline unsigned ReadBoundInterfaceDataWord() {
    const volatile auto& registry = BoundInterfaceRegistry();
    return reinterpret_cast<unsigned>(registry.data);
}

template <unsigned Offset = 0>
struct BoundInterfaceRegistryLocation {
    [[gnu::always_inline]] static inline unsigned Address() {
        return reinterpret_cast<unsigned>(&BoundInterfaceRegistry()) + Offset;
    }
};
inline constexpr BoundInterfaceRegistryLocation<> kBoundInterfaceRegistryHeader;
inline constexpr BoundInterfaceRegistryLocation<offsetof(array::pairs::PairVec, data)>
    kBoundInterfaceRegistryData;
inline constexpr BoundInterfaceRegistryLocation<offsetof(array::pairs::PairVec, count)>
    kBoundInterfaceRegistryCount;

}  // namespace nfs::sim
