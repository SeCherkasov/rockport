#pragma once

#include "game/containers/policy_array.h"

namespace nfs::world {

struct RenderViewListenerRegistry {
    static constexpr unsigned InlineCapacity = 20;

    array::Array descriptor;
    unsigned inlineWords[InlineCapacity];

    void** Entries() const { return reinterpret_cast<void**>(descriptor.data); }
    unsigned Count() const { return static_cast<unsigned>(descriptor.count); }
};
static_assert(offsetof(RenderViewListenerRegistry, inlineWords) == 0x10);
static_assert(sizeof(RenderViewListenerRegistry) == 0x60);

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern RenderViewListenerRegistry renderViewListeners;
#endif
}  // namespace detail

inline __attribute__((always_inline)) RenderViewListenerRegistry& RenderViewListeners() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::renderViewListeners;
#else
    return *reinterpret_cast<RenderViewListenerRegistry*>(0x009b37c8u);
#endif
}

}  // namespace nfs::world
