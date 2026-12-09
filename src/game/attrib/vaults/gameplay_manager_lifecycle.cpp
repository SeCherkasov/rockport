#include "game/array/element_lifetime.h"
#include "game/attrib/original_data/owned_record_names.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_vault.h"

#include "core/fill.h"
#include "core/original.h"
#include "game/file/bfile_system.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/runtime_memory.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array {
template<unsigned Vtable, unsigned Member>
void NFS_THISCALL DestroyRegistered(void* self);
}
namespace nfs::attrib {
void NFS_THISCALL Release_5f1830(void* self);
}
namespace nfs::race {
}
namespace nfs::stl { void NFS_THISCALL ListClear_5e5c10(void* self); }

namespace nfs::attrib {
namespace {

void ReleaseWords(GameplayManager& manager, void* first) {
    if (first != nullptr) {
        const unsigned bytes =
            (reinterpret_cast<unsigned>(manager.field_88) -
             reinterpret_cast<unsigned>(first)) & 0xfffffffcu;
        memory::FastMem::Global().Free(first, bytes, nullptr);
    }
    manager.field_80 = nullptr;
    manager.field_84 = nullptr;
    manager.field_88 = nullptr;
}

void ReleasePendingList(GameplayManager& manager) {
    stl::ListClear_5e5c10(&manager.PendingList());
    void* const sentinel = manager.field_2a8;
    if (sentinel != nullptr) {
        memory::FastMem::Global().Free(sentinel, 0xc, nullptr);
    }
    manager.field_2a8 = nullptr;
}

void DestroyDefaults(GameplayManager& manager) {
    using ArrayDestructor = void NFS_STDCALL(void*, unsigned, int, void*);
    ::nfs::array::DestroyElements(
        manager.timers, 0x24, 8, reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005ddef0u)));
}

void ReleaseMember(void* payload) {
    auto& cleanup = *static_cast<detail::GameplayManagerCleanup*>(payload);
    const int stage = cleanup.stage;
    // Each native unwind-map entry names the next enclosing state before it
    // calls its funclet, including when that funclet itself fails.
    cleanup.stage = stage - 1;
    if (stage == 0) {
        // Constructor and destructor funclets differ in their null adjustment.
        stl::ReleaseFastEightByteVectorStorage(cleanup.interfaceObject);
        return;
    }
    auto& manager = *cleanup.manager;
    switch (stage) {
    case 8:
        ReleasePendingList(manager);
        break;
    case 7:
        DestroyDefaults(manager);
        break;
    case 6:
        manager.tree_138.Release<stl::Node18>();
        break;
    case 5:
        manager.tree_12c.Release<stl::Node18>();
        break;
    case 4:
        manager.Tree98().Release<stl::Node24>();
        break;
    case 3:
        manager.tree_8c.Release<stl::Node18>();
        break;
    case 2:
        ReleaseWords(manager, manager.field_80);
        break;
    case 1:
        // This existing specialization preserves both vptr stores and the
        // fresh registrationOwner read between unregister and sorted removal.
        array::DestroyRegistered<0x0089187cu, 0x004258d0u>(&manager);
        break;
    }
}

void DestroyOwnedState(void* payload) {
    auto& cleanup = *static_cast<detail::GameplayManagerCleanup*>(payload);
    auto& manager = *cleanup.manager;
    manager.vtable = NFS_AT(rdata_008A3AB4);
    void* const words = manager.field_80;
    cleanup.stage = 8;
    ReleaseWords(manager, words);

    void* const speedTraps = manager.field_b0;
    if (speedTraps != nullptr) {
        memory::runtime::Release(speedTraps);
    }
    void* const milestones = manager.field_a8;
    manager.field_b0 = nullptr;
    manager.field_ac = 0;
    if (milestones != nullptr) {
        memory::runtime::Release(milestones);
    }
    manager.field_a8 = nullptr;
    manager.field_a4 = 0;

    while (manager.field_2bc != 0) {
        manager.RemoveIcon(0);
    }
    manager.ClearStockCars();
    manager.FindVault(reinterpret_cast<const char*>(NFS_AT(gameplayCoreVaultName)))->Unload();

    void* const queue = manager.field_2c4;
    if (queue != nullptr) {
        memory::runtime::Release(queue);
    }
    void* const raceData = manager.raceData;
    manager.field_2bc = 0;
    manager.field_2c0 = 0;
    manager.field_2c4 = nullptr;
    if (raceData != nullptr) {
        memory::GeneralHeap::Free(raceData);
        manager.raceData = nullptr;
    }

    void* const primary = manager.primaryData;
    manager.field_6c = 0;
    manager.field_70 = 0;
    if (primary != nullptr) {
        memory::runtime::Release(primary);
        manager.primaryData = nullptr;
    }
    void* const secondary = manager.secondaryData;
    if (secondary != nullptr) {
        memory::runtime::Release(secondary);
        manager.secondaryData = nullptr;
    }
    void* const shared = manager.sharedImageData;
    if (shared != nullptr) {
        memory::runtime::Release(shared);
        manager.sharedImageData = nullptr;
    }

    manager.ReleaseStateArena();
    Release_5f1830(&manager);
    file::BFile* const input = manager.inputFile;
    if (input != nullptr) {
        file::BFileSystem::Close(input);
        manager.inputFile = nullptr;
    }

    // Normal member destruction consumes the same map indices as exceptional
    // destruction. Nested boundaries keep lower stages live if one throws.
    detail::UnwindGameplayManager(payload);
}

}  // namespace

namespace detail {
void UnwindGameplayManager(void* payload) {
    auto& cleanup = *static_cast<GameplayManagerCleanup*>(payload);
    while (cleanup.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseMember, UnwindGameplayManager, payload);
    }
}
}  // namespace detail

void GameplayManager::Destroy() {
    detail::GameplayManagerCleanup cleanup{this, -1,
        this != nullptr ? reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(this) + 8u) : nullptr};
    platform::RunWithRuntimeCleanup(DestroyOwnedState, detail::UnwindGameplayManager, &cleanup);
}

void GameplayManager::Reset() {
    tree_12c.Clear<stl::Node18>();
    tree_138.Clear<stl::Node18>();
    scratchCurrent = reinterpret_cast<void*>(field_120);
    ResetMilestoneTracking();
    ResetMilestones();
    ResetSpeedTraps();
    ZeroWordsBlock(counters, 0x10);
    ResetTimers();
    field_108 = 0;
    field_11c = 0;
    field_10c = 0;
    field_110 = 0;
    stl::ListClear_5e5c10(&PendingList());
}

}  // namespace nfs::attrib
