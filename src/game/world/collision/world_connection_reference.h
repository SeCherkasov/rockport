#pragma once

#include <cstddef>

namespace nfs::world {

// Four observed words of a WorldConn reference, including its cached views.
struct __attribute__((may_alias)) WorldConnectionReference {
    unsigned volatile id;
    void* volatile record;
    void* volatile firstInterior;
    void* volatile secondInterior;

    WorldConnectionReference* InitializeDirect(unsigned requestedId);
    WorldConnectionReference* InitializeFromHolder(const unsigned* holder);
    void EnsureAcquired();
    void Rebind(unsigned requestedId);
    void Unlock();
    void Destroy();
    void DestroyWithCachedRecord(void* cachedRecord);

private:
    friend struct WorldConnectionReferenceEntries;
    void Publish(void* acquired);
    void ReleaseCachedRecord(void* cachedRecord);
    void* AcquireIfNeeded();
    void* RebindResult(unsigned requestedId);
};
static_assert(offsetof(WorldConnectionReference, id) == 0);
static_assert(offsetof(WorldConnectionReference, record) == 4);
static_assert(offsetof(WorldConnectionReference, firstInterior) == 8);
static_assert(offsetof(WorldConnectionReference, secondInterior) == 0xc);
static_assert(sizeof(WorldConnectionReference) == 0x10);

}  // namespace nfs::world
