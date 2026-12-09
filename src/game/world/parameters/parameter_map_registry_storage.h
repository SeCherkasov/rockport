#pragma once

#include "game/containers/intrusive_list_disposal.h"
#include "game/runtime/exit_registry.h"

namespace nfs::world {

void ReleaseAutoParameterAccessors();
void ReleaseParameterMapRegistry();

struct ParameterMapRegistryStorage {
    containers::IntrusiveObjectList waitingAccessors;
    unsigned waitingGuard;
    containers::RingLinks loadedMaps;
    unsigned loadedGuard;
};
static_assert(offsetof(ParameterMapRegistryStorage, waitingAccessors) == 0x00);
static_assert(offsetof(ParameterMapRegistryStorage, waitingGuard) == 0x08);
static_assert(offsetof(ParameterMapRegistryStorage, loadedMaps) == 0x0c);
static_assert(offsetof(ParameterMapRegistryStorage, loadedGuard) == 0x14);
static_assert(sizeof(ParameterMapRegistryStorage) == 0x18);

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ParameterMapRegistryStorage parameterMapRegistryStorage;
#endif

inline __attribute__((always_inline)) containers::RingLinks* EnsureParameterRing(
    containers::RingLinks& head, unsigned& guard, void (*release)()) {
    // The original tests the low byte, updates the whole guard word, and
    // publishes both links before registering cleanup.
    if ((reinterpret_cast<const volatile unsigned char&>(guard) & 1u) == 0u) {
        auto& flags = static_cast<volatile unsigned&>(guard);
        flags = flags | 1u;
        auto& links = static_cast<volatile containers::RingLinks&>(head);
        links.next = &head;
        links.previous = &head;
        runtime::ExitRegistry::RegisterAtExit(release);
    }
    return &head;
}
}  // namespace detail

inline __attribute__((always_inline)) ParameterMapRegistryStorage& ParameterMapRegistryState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::parameterMapRegistryStorage;
#else
    return *reinterpret_cast<ParameterMapRegistryStorage*>(0x009b37acu);
#endif
}

inline __attribute__((always_inline)) containers::RingLinks* EnsureWaitingParameterAccessors() {
    auto& state = ParameterMapRegistryState();
    return detail::EnsureParameterRing(
        state.waitingAccessors.head, state.waitingGuard, &ReleaseAutoParameterAccessors);
}

inline __attribute__((always_inline)) containers::RingLinks* EnsureLoadedParameterMaps() {
    auto& state = ParameterMapRegistryState();
    return detail::EnsureParameterRing(state.loadedMaps, state.loadedGuard, &ReleaseParameterMapRegistry);
}

}  // namespace nfs::world
