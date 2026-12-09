#include "game/race/icons/world_icon_assets.h"
#include "game/attrib/database/current_database.h"
#include "game/array/element_lifetime.h"
#include "game/attrib/vaults/gameplay_manager_asm.h"
#include "game/containers/linked_list.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/fill.h"
#include "core/original.h"
#include "game/attrib/database/database.h"
#include "game/containers/word_range.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <new>

namespace nfs::sweep25 {
namespace bounddetail { struct Traits0042e340; }
template<class Traits>
void* NFS_THISCALL ConstructBound(void* self, void* argument);
}

namespace nfs::attrib {
constinit GameplayManager* volatile detail::currentGameplayManager = nullptr;

namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct Construction {
    detail::GameplayManagerCleanup cleanup;
    const char* dataPath;
};

void ReleaseConstruction(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    detail::UnwindGameplayManager(&operation.cleanup);
}

struct WordCopy {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* destination) {
        return containers::CopyWords(first, last, destination);
    }
};

void ConstructMembers(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    auto* const self = operation.cleanup.manager;
    // Preparation and the constructor's state0 funclet use raw self+8 even
    // for null self; the registered-base constructor instead receives null.
    void* const interfaceObject = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(self) + 8u);
    operation.cleanup.interfaceObject = interfaceObject;
    using Prepare = void NFS_THISCALL(void*, int);
    CodeAddress<Prepare*>(0x005d8660u)(interfaceObject, 1);

    // Native state0 starts only after interface preparation succeeds.
    operation.cleanup.stage = 0;
    sweep25::ConstructBound<sweep25::bounddetail::Traits0042e340>(
        self, self != nullptr ? interfaceObject : nullptr);

    auto& manager = *self;
    manager.vtable = NFS_AT(rdata_008A3AB4);
    manager.dataPath = operation.dataPath;
    manager.inputFile = nullptr;
    manager.field_20 = 0;
    manager.field_24 = nullptr;
    manager.field_28 = nullptr;
    manager.coreData = nullptr;
    manager.unk_30 = 0;
    manager.primaryData = nullptr;
    manager.unk_3c = 0;
    manager.secondaryData = nullptr;
    manager.sharedImageData = nullptr;
    manager.field_4c = 0;
    manager.field_50 = nullptr;
    manager.field_54 = nullptr;
    manager.field_58 = nullptr;
    manager.unk_5c = 0;
    manager.field_60 = 0;
    manager.unk_64 = 0;
    manager.classTableStorage = nullptr;
    manager.field_6c = 0;
    manager.field_70 = 0;
    manager.field_74 = 0;
    manager.raceData = nullptr;
    manager.field_80 = nullptr;
    manager.field_84 = nullptr;
    manager.field_88 = nullptr;

    // The original skips an explicit state1 store: state2 owns the completed
    // registered base and the now-empty word buffer before the first tree.
    operation.cleanup.stage = 2;
    manager.tree_8c.Initialize<stl::Node18>();
    operation.cleanup.stage = 3;
    manager.Tree98().Initialize<stl::Node24>();
    operation.cleanup.stage = 4;

    manager.field_a4 = 0;
    manager.field_a8 = nullptr;
    manager.field_ac = 0;
    manager.field_b0 = nullptr;
    manager.bountySpawnCount = 0;
    manager.field_108 = 0;
    manager.field_10c = 0;
    manager.field_110 = 0;
    manager.field_111 = 0;
    manager.field_114 = 0;
    manager.field_118 = 0;
    manager.field_11c = 0;
    manager.field_120 = 0;
    manager.scratchCurrent = nullptr;
    manager.field_128 = 0;

    manager.tree_12c.Initialize<stl::Node18>();
    operation.cleanup.stage = 5;
    manager.tree_138.Initialize<stl::Node18>();

    operation.cleanup.stage = 6;
    // The array construction scope owns cleanup of a partially built array.
    ::nfs::array::ConstructElements(
        manager.timers, 0x24, 8,
        CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005e5040u),
        CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005ddef0u));

    operation.cleanup.stage = 7;
    manager.field_2a8 = ::nfs::containers::NodeList::CreateSentinel(0xcu);
    manager.field_2ac = nullptr;
    manager.field_2b4 = 0;
    manager.field_2b5 = 0;
    manager.field_2b8 = 0;
    manager.field_2bc = 0;
    manager.field_2c0 = 0;
    manager.field_2c4 = nullptr;
    manager.field_2c8 = 0;
    manager.field_2c9 = 0;
    manager.field_2ca = 0;
    manager.field_2cb = 0;
    manager.field_2cc = 0;
    manager.field_2cd = 0;
    manager.field_2ce = 0;
    manager.field_2cf = 0;
    manager.field_2d0 = 0;
    manager.field_2d4 = nullptr;

    operation.cleanup.stage = 8;
    manager.field_54 = Database::FindClass(
        ::nfs::attrib::CurrentDatabase(), 0x5cea9d46u);
    manager.field_58 = Database::FindClass(
        ::nfs::attrib::CurrentDatabase(), 0xe4c3d904u);
    manager.primaryVault = nullptr;
    manager.secondaryVault = nullptr;
    FillWords(manager.counters, 0, 0x10);
    FillWords(manager.bountySpawnKeys, 0, GameplayManager::kMaximumBountySpawnPoints);

    manager.Words().Reserve<WordCopy>(0x10);
    void* const block = memory::GeneralHeap::Allocate(0x4000, 0);
    manager.field_120 = reinterpret_cast<unsigned>(block);
    manager.scratchCurrent = block;
    manager.field_128 = 0x4000;
    manager.Reset();
    operation.cleanup.stage = -1;
}

struct Creation {
    const char* dataPath;
    GameplayManager* allocation;
    bool armed;
};

void ReleaseAllocation(void* payload) {
    auto& operation = *static_cast<Creation*>(payload);
    if (operation.armed) {
        operation.armed = false;
        // Original875f20 calls652b40, which forwards only this pointer to
        // runtime7c7250; its two placement-delete arguments are unused.
        memory::runtime::Release(operation.allocation);
    }
}

void ConstructAllocated(void* payload) {
    auto& operation = *static_cast<Creation*>(payload);
    auto* manager = operation.allocation;
    if (manager != nullptr) {
        manager = GameplayManager::Construct(manager, operation.dataPath);
    }
    operation.armed = false;
    detail::currentGameplayManager = manager;
    // The native expression publishes and calls even when allocation is null.
    manager->LoadCoreChunk();
}
}  // namespace

void GameplayManager::DestroyCurrent() {
    auto* const held = detail::currentGameplayManager;
    if (held != nullptr) {
        // 0x005DD790 uses the scalar-deleting virtual entry on the live owner.
        using Delete = void NFS_THISCALL(GameplayManager*, unsigned);
        const auto* const table = reinterpret_cast<Delete* const*>(held->vtable);
        table[0](held, 1u);
    }
    detail::currentGameplayManager = nullptr;
}

GameplayManager* GameplayManager::Construct(void* storage, const char* dataPath) {
    auto* const manager = static_cast<GameplayManager*>(storage);
    if (manager != nullptr) {
        ::new (storage) GameplayManager;
    }
    Construction operation{{manager, -1, nullptr}, dataPath};
    platform::RunWithRuntimeCleanup(ConstructMembers, ReleaseConstruction, &operation);
    return manager;
}

void GameplayManager::Create(const char* dataPath) {
    // This opaque two-word chain retains its original provider boundaries.
    using Pair = unsigned(unsigned, unsigned);
    unsigned pair[2] = {
        NFS_AT(data_008F59D0, 0x20),
        reinterpret_cast<unsigned>(&race::IconAssets().bountyDivisor),
    };
    const unsigned address = reinterpret_cast<unsigned>(pair);
    unsigned value = CodeAddress<Pair*>(0x005f8e30u)(address, address);
    CodeAddress<Pair*>(0x005f8dc0u)(0x54c54946u, value);
    unsigned chain = CodeAddress<Pair*>(0x005f8ce0u)(0x3d4e5abdu, 0x1c1fda99u);
    value = CodeAddress<Pair*>(0x005f8e30u)(0x17, 0x17);
    CodeAddress<Pair*>(0x005f8dc0u)(0xf5d5e94au, value);
    chain = CodeAddress<Pair*>(0x005f8ea0u)(chain, 0x3d4e5abdu);
    value = CodeAddress<Pair*>(0x005f8e30u)(2, 2);
    CodeAddress<Pair*>(0x005f8dc0u)(0x1c4f5f88u, value);
    if (CodeAddress<Pair*>(0x005f8d50u)(chain, 0xf5d5e94au) == 0x9f0f7e84u) {
        return;
    }

    auto* const raw = static_cast<GameplayManager*>(memory::runtime::Allocate(0x2d8));
    Creation operation{dataPath, raw, true};
    platform::RunWithRuntimeCleanup(ConstructAllocated, ReleaseAllocation, &operation);
}

}  // namespace nfs::attrib
