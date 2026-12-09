#pragma once

#include "game/containers/policy_array.h"

namespace nfs::sim {

inline constexpr unsigned kSmackablePhysicsCapacity = 160;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
struct SmackablePhysicsRegistry {
    array::Array descriptor;
    unsigned inlineEntries[kSmackablePhysicsCapacity];
};

static_assert(offsetof(SmackablePhysicsRegistry, inlineEntries) == 0x10);
static_assert(sizeof(SmackablePhysicsRegistry) == 0x290);
extern SmackablePhysicsRegistry smackablePhysicsBindings;
}
#endif

inline array::Array& SmackablePhysicsBindings() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::smackablePhysicsBindings.descriptor;
#else
    return *reinterpret_cast<array::Array*>(0x0092ca88u);
#endif
}

}  // namespace nfs::sim
