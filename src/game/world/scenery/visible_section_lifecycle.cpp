#include "game/world/legacy/visiblesectionmanager.h"

#include "core/fill.h"
#include "core/hook.h"
#include "game/runtime/exit_registry.h"

namespace nfs::world {
namespace detail {
constinit VisibleSectionManager sharedVisibleSectionManager{};
}  // namespace detail

namespace {

using containers::RingLinks;
constexpr auto kRegionRingBytes = offsetof(VisibleSectionManager, unk_50);

RingLinks& RingAt(VisibleSectionManager& manager, unsigned offset) {
    auto* const storage = reinterpret_cast<unsigned char*>(&manager);
    return *reinterpret_cast<RingLinks*>(storage + offset);
}

RingLinks& FreeRecords(VisibleSectionManager& manager) {
    return RingAt(manager, offsetof(VisibleSectionManager, field_6424));
}

}  // namespace

void VisibleSectionManager::InitializeStorage() {
    for (unsigned offset = 0; offset < kRegionRingBytes; offset += sizeof(RingLinks))
        RingLinks::InitializeSentinel(&RingAt(*this, offset));
    RingLinks& freeRecords = FreeRecords(*this);
    RingLinks::InitializeSentinel(&freeRecords);

    unk_50 = 0;
    field_54 = nullptr;
    field_58 = nullptr;
    field_5c = nullptr;
    ZeroWordsBlock(unk_60, sizeof(unk_60) / sizeof(unk_60[0]));
    field_2c20 = 0;
    for (Record& record : records) {
        auto* const last = static_cast<RingLinks*>(freeRecords.previous);
        last->next = &record.links;
        freeRecords.previous = &record.links;
        record.links.next = &freeRecords;
        record.links.previous = last;
    }
    unk_642c = 0;
    ZeroWordsBlock(field_6430, sizeof(field_6430) / sizeof(field_6430[0]));
}

void VisibleSectionManager::ReleaseStorage() {
    // The native free-ring comparison is with itself, so the embedded records
    // are detached without freeing them. The independent region rings are drained.
    RingLinks::InitializeSentinel(&FreeRecords(*this));
    for (unsigned offset = kRegionRingBytes; offset != 0;) {
        offset -= sizeof(RingLinks);
        RingAt(*this, offset).ClearRuntimeNodes();
    }
}

VisibleSectionManager* NFS_THISCALL ConstructVisibleSectionManager(VisibleSectionManager* manager) {
    manager->InitializeStorage();
    return manager;
}

VisibleSectionManager* NFS_THISCALL DestroyVisibleSectionManager(VisibleSectionManager* manager) {
    manager->ReleaseStorage();
    return manager;
}

void ReleaseSharedVisibleSectionManager() {
    VisibleSectionManager::Shared().ReleaseStorage();
}

// Startup slot 0x008EAF10 initializes the fixed manager before registering teardown.
int InitializeSharedVisibleSectionManager() {
    VisibleSectionManager::Shared().InitializeStorage();
    return runtime::ExitRegistry::RegisterAtExit(ReleaseSharedVisibleSectionManager);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072e9e0, nfs::world::ConstructVisibleSectionManager);
NFS_DIAGNOSTIC_CODE(0x0072e9e0, nfs::world::ConstructVisibleSectionManager);
NFS_BIND_CODE(0x0072eae0, nfs::world::DestroyVisibleSectionManager);
NFS_DIAGNOSTIC_CODE(0x0072eae0, nfs::world::DestroyVisibleSectionManager);
NFS_BIND_CODE(0x0088b200, nfs::world::InitializeSharedVisibleSectionManager);
NFS_DIAGNOSTIC_CODE(0x0088b200, nfs::world::InitializeSharedVisibleSectionManager);
NFS_BIND_CODE(0x0088ecc0, nfs::world::ReleaseSharedVisibleSectionManager);
NFS_DIAGNOSTIC_CODE(0x0088ecc0, nfs::world::ReleaseSharedVisibleSectionManager);
