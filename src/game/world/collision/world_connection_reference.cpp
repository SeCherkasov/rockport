#include "game/world/original_data/objects.h"
#include "game/world/collision/world_connection_reference.h"
#include "game/world/collision/world_connection_server.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));

volatile Word& ReferenceCount() {
    return *reinterpret_cast<volatile Word*>(::nfs::world::kWorldConnectionReferenceId.Address());
}
void* Interior(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
}  // namespace

void WorldConnectionReference::Publish(void* acquired) {
    void* const first = Interior(acquired, 0x40u);
    record = acquired;
    void* const second = Interior(acquired, 0x50u);
    firstInterior = first;
    secondInterior = second;
}

WorldConnectionReference* WorldConnectionReference::InitializeDirect(
        unsigned requestedId) {
    const unsigned captured = static_cast<const volatile unsigned&>(requestedId);
    id = captured;
    record = nullptr;
    firstInterior = nullptr;
    // Native leaves +c untouched for the zero-ID direct constructor.
    if (captured != 0u)
        Publish(WorldConnectionServer::Current()->Acquire(captured));
    const unsigned count = ReferenceCount();
    ReferenceCount() = count + 1u;
    return this;
}

WorldConnectionReference* WorldConnectionReference::InitializeFromHolder(
        const unsigned* holder) {
    id = *reinterpret_cast<const volatile Word*>(holder);
    const unsigned captured = id;
    record = nullptr;
    firstInterior = nullptr;
    secondInterior = nullptr;
    if (captured != 0u)
        Publish(WorldConnectionServer::Current()->Acquire(captured));
    return this;
}

void* WorldConnectionReference::AcquireIfNeeded() {
    void* const cached = record;
    if (cached != nullptr) return cached;
    const unsigned captured = id;
    if (captured == 0u) return nullptr;
    void* const acquired = WorldConnectionServer::Current()->Acquire(captured);
    Publish(acquired);
    // The physical rebind exit retains native's last ADD EAX,50.
    return Interior(acquired, 0x50u);
}

void WorldConnectionReference::EnsureAcquired() {
    AcquireIfNeeded();
}

void WorldConnectionReference::Unlock() {
    ReleaseCachedRecord(record);
}

void WorldConnectionReference::ReleaseCachedRecord(void* cachedRecord) {
    if (cachedRecord != nullptr) {
        const unsigned captured = id;
        if (captured != 0u) {
            WorldConnectionServer::Current()->Release(captured);
            record = nullptr;
            firstInterior = nullptr;
            secondInterior = nullptr;
        }
    }
}

void WorldConnectionReference::Destroy() {
    DestroyWithCachedRecord(record);
}

void WorldConnectionReference::DestroyWithCachedRecord(void* cachedRecord) {
    ReleaseCachedRecord(cachedRecord);
    const unsigned count = ReferenceCount();
    ReferenceCount() = count - 1u;
}

void WorldConnectionReference::Rebind(unsigned requestedId) {
    RebindResult(requestedId);
}

void* WorldConnectionReference::RebindResult(unsigned requestedId) {
    const unsigned captured = static_cast<const volatile unsigned&>(requestedId);
    const unsigned previous = id;
    if (captured != previous) {
        if (record != nullptr && previous != 0u) {
            WorldConnectionServer::Current()->Release(previous);
            record = nullptr;
            firstInterior = nullptr;
            secondInterior = nullptr;
        }
        id = captured;
    }
    return AcquireIfNeeded();
}

struct WorldConnectionReferenceEntries {
    static void* Rebind(WorldConnectionReference* reference, unsigned id) {
        return reference->RebindResult(id);
    }
};

void NFS_THISCALL EnsureBlock_784f40(void* self) {
    static_cast<WorldConnectionReference*>(self)->EnsureAcquired();
}
void NFS_THISCALL Unlock_781e70(void* self) {
    static_cast<WorldConnectionReference*>(self)->Unlock();
}
void* NFS_THISCALL Build_786980(void* self, void* holder) {
    return static_cast<WorldConnectionReference*>(self)->InitializeFromHolder(
        static_cast<const unsigned*>(holder));
}
}  // namespace nfs::world

namespace nfs::sweep04 {
void* NFS_THISCALL WorldConn_Reference_Reference(void* self, void* id) {
    return static_cast<world::WorldConnectionReference*>(self)->InitializeDirect(
        reinterpret_cast<unsigned>(id));
}
void NFS_THISCALL ReleaseAndDecrement_7831e0(void* self) {
    static_cast<world::WorldConnectionReference*>(self)->Destroy();
}
}  // namespace nfs::sweep04

namespace nfs::sweep13 {
void* NFS_THISCALL SetKeyAndRefreshRecord_7869c0(void* self, void* id) {
    return world::WorldConnectionReferenceEntries::Rebind(
        static_cast<world::WorldConnectionReference*>(self),
        reinterpret_cast<unsigned>(id));
}
}  // namespace nfs::sweep13

NFS_BIND_CODE(0x00786940, nfs::sweep04::WorldConn_Reference_Reference);
NFS_DIAGNOSTIC_CODE(0x00786940, nfs::sweep04::WorldConn_Reference_Reference);
NFS_BIND_CODE(0x007831e0, nfs::sweep04::ReleaseAndDecrement_7831e0);
NFS_DIAGNOSTIC_CODE(0x007831e0, nfs::sweep04::ReleaseAndDecrement_7831e0);
NFS_BIND_CODE(0x007869c0, nfs::sweep13::SetKeyAndRefreshRecord_7869c0);
NFS_DIAGNOSTIC_CODE(0x007869c0, nfs::sweep13::SetKeyAndRefreshRecord_7869c0);
NFS_BIND_CODE(0x00784f40, nfs::world::EnsureBlock_784f40);
NFS_DIAGNOSTIC_CODE(0x00784f40, nfs::world::EnsureBlock_784f40);
NFS_BIND_CODE(0x00786980, nfs::world::Build_786980);
NFS_DIAGNOSTIC_CODE(0x00786980, nfs::world::Build_786980);
NFS_BIND_CODE(0x00781e70, nfs::world::Unlock_781e70);
NFS_DIAGNOSTIC_CODE(0x00781e70, nfs::world::Unlock_781e70);
