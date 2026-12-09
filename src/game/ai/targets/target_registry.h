#pragma once

#include "game/ai/targets/target.h"
#include "game/containers/intrusive_list_disposal.h"

namespace nfs::ai {

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern containers::IntrusiveObjectList targetRegistry;
#endif
}  // namespace detail

inline __attribute__((always_inline)) containers::IntrusiveObjectList& TargetRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::targetRegistry;
#else
    return *reinterpret_cast<containers::IntrusiveObjectList*>(0x0090d878u);
#endif
}

// The caller has already excluded the sentinel. A null hook stays null.
inline AITarget* TargetFromRegistryLink(void* link) {
    const auto address = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<AITarget*>(address ? address - offsetof(AITarget, next) : 0u);
}

}  // namespace nfs::ai
