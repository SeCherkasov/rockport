#pragma once

#include "game/sim/interface_index.h"

namespace nfs::sim {
namespace detail {

struct InterfaceIndexSlot {
    InterfaceIndex index;
    unsigned char unk_10[0x20];
};

struct InterfaceIndexStorage {
    InterfaceIndexSlot entity[4];
    InterfaceIndexSlot registered[5];
};

static_assert(sizeof(InterfaceIndexSlot) == 0x30);
static_assert(offsetof(InterfaceIndexStorage, registered) == 0xc0);
static_assert(sizeof(InterfaceIndexStorage) == 0x1b0);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern InterfaceIndexStorage interfaceIndices __asm__("nfs_sim_interface_indices");
#endif

}  // namespace detail

enum class InterfaceIndexGroup { Entity, Registered };

template <InterfaceIndexGroup Group>
struct InterfaceIndexLocation {
    static constexpr auto Immediate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        if constexpr (Group == InterfaceIndexGroup::Registered) return detail::interfaceIndices.registered;
        else return detail::interfaceIndices.entity;
#else
        return Group == InterfaceIndexGroup::Registered ? 0x0092d848u : 0x0092d788u;
#endif
    }

    [[gnu::always_inline]] static inline unsigned Address(unsigned offset = 0u) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(Immediate()) + offset;
#else
        return Immediate() + offset;
#endif
    }
};

using EntityInterfaceIndices = InterfaceIndexLocation<InterfaceIndexGroup::Entity>;
using RegisteredInterfaceIndices = InterfaceIndexLocation<InterfaceIndexGroup::Registered>;

inline constexpr unsigned kInterfaceIndexStride = sizeof(detail::InterfaceIndexSlot);
inline constexpr unsigned kWorldPlayerIndex = 1u;
inline constexpr unsigned kWorldPlayerIndexOffset = kWorldPlayerIndex * kInterfaceIndexStride;
inline constexpr unsigned kWorldPlayerWordsOffset =
    kWorldPlayerIndexOffset + offsetof(InterfaceIndex, words);
inline constexpr unsigned kWorldPlayerCountOffset =
    kWorldPlayerIndexOffset + offsetof(InterfaceIndex, count);
inline constexpr unsigned kFrontendPlayerIndexOffset = 4u * kInterfaceIndexStride;

}  // namespace nfs::sim
