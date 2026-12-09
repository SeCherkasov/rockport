#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_collections.h"
#include "game/attrib/vaults/gameplay_records.h"

#include "core/hook.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

#include <new>

namespace nfs::attrib {

namespace {

enum class RecordAction { AllocateMilestones, ResetMilestones,
                          AllocateSpeedTraps, ResetSpeedTraps, FindBountySpawns };

struct RecordCollection {
    GameplayManager* manager;
    RecordAction action;
    CollectionHandle handle;
    containers::NodeList keys;
    bool handleArmed;
    bool listArmed;
};

void ReleaseHandle(void* payload) {
    auto& operation = *static_cast<RecordCollection*>(payload);
    if (operation.handleArmed) {
        operation.handleArmed = false;
        operation.handle.Release();
    }
}

void ReleaseList(void* payload) {
    auto& operation = *static_cast<RecordCollection*>(payload);
    auto& list = operation.keys;
    auto* node = static_cast<containers::RingLinks*>(list.head->next);
    list.head->next = list.head;
    list.head->previous = list.head;
    // Native state1 becomes state0 after detaching, before freeing nodes.
    operation.listArmed = false;
    list.size = 0;
    while (node != list.head) {
        auto* const next = static_cast<containers::RingLinks*>(node->next);
        memory::FastMem::Global().Free(node, 0xc, nullptr);
        node = next;
    }
    if (list.head != nullptr) {
        memory::FastMem::Global().Free(list.head, 0xc, nullptr);
    }
    list.head = nullptr;
}

void ReleaseFailedCollection(void* payload) {
    auto& operation = *static_cast<RecordCollection*>(payload);
    if (operation.listArmed) {
        // The handle's state0 cleanup also runs when state1 cleanup throws.
        platform::RunWithRuntimeCleanup(ReleaseList, ReleaseHandle, payload);
    }
    ReleaseHandle(payload);
}

template<class Record>
unsigned char* AllocateRecords(unsigned count) {
    auto* const storage = static_cast<unsigned char*>(
        memory::runtime::Allocate(count * sizeof(Record)));
    if (storage != nullptr && static_cast<int>(count - 1u) >= 0) {
        unsigned remaining = count;
        auto* next = storage;
        do {
            auto* const record = ::new (next) Record;
            record->Initialize();
            next += sizeof(Record);
        } while (--remaining != 0);
    }
    return storage;
}

template<class Record>
void RefreshRecords(const containers::NodeList& keys, unsigned char* storage) {
    for (auto* node = static_cast<containers::RingLinks*>(keys.head->next);
         node != keys.head; node = static_cast<containers::RingLinks*>(node->next)) {
        auto* const record = reinterpret_cast<Record*>(storage);
        record->Refresh(reinterpret_cast<containers::RingValueNode*>(node)->value);
        storage += sizeof(Record);
    }
}

void CollectRecords(void* payload) {
    auto& operation = *static_cast<RecordCollection*>(payload);
    auto& manager = *operation.manager;
    unsigned collectionKey;
    unsigned ancestorKey;
    switch (operation.action) {
    case RecordAction::AllocateMilestones:
    case RecordAction::ResetMilestones:
        collectionKey = 0x1d975142u;
        ancestorKey = 0xa3d34781u;
        break;
    case RecordAction::AllocateSpeedTraps:
    case RecordAction::ResetSpeedTraps:
        collectionKey = 0x49511906u;
        ancestorKey = 0xb05871d3u;
        break;
    case RecordAction::FindBountySpawns:
        collectionKey = 0x3d48e303u;
        ancestorKey = 0xa7bccf63u;
        break;
    }
    operation.handle.BindByKey(0x5cea9d46u, collectionKey, 8);
    operation.handleArmed = true;
    operation.keys.Initialize(0xc);
    operation.listArmed = true;
    GameplayCollections::CollectDescendantKeys(&operation.handle,
                                              &operation.keys, ancestorKey);

    switch (operation.action) {
    case RecordAction::AllocateMilestones: {
        const unsigned count = operation.keys.size;
        manager.field_a4 = count;
        auto* const records = AllocateRecords<MilestoneRecord>(count);
        manager.field_a8 = records;
        RefreshRecords<MilestoneRecord>(operation.keys, records);
        break;
    }
    case RecordAction::ResetMilestones:
        RefreshRecords<MilestoneRecord>(operation.keys, manager.field_a8);
        break;
    case RecordAction::AllocateSpeedTraps: {
        const unsigned count = operation.keys.size;
        manager.field_ac = count;
        auto* const records = AllocateRecords<SpeedTrapRecord>(count);
        manager.field_b0 = records;
        RefreshRecords<SpeedTrapRecord>(operation.keys, records);
        break;
    }
    case RecordAction::ResetSpeedTraps:
        RefreshRecords<SpeedTrapRecord>(operation.keys, manager.field_b0);
        break;
    case RecordAction::FindBountySpawns:
        manager.bountySpawnCount = 0;
        for (auto* node = static_cast<containers::RingLinks*>(operation.keys.head->next);
             node != operation.keys.head;
             node = static_cast<containers::RingLinks*>(node->next)) {
            manager.bountySpawnKeys[manager.bountySpawnCount] =
                reinterpret_cast<containers::RingValueNode*>(node)->value;
            const unsigned filled = manager.bountySpawnCount + 1u;
            manager.bountySpawnCount = filled;
            if (filled >= GameplayManager::kMaximumBountySpawnPoints) {
                break;
            }
        }
        break;
    }
    ReleaseList(payload);
    ReleaseHandle(payload);
}

void RunCollection(GameplayManager* manager, RecordAction action) {
    RecordCollection operation;
    operation.manager = manager;
    operation.action = action;
    operation.handleArmed = false;
    operation.listArmed = false;
    platform::RunWithRuntimeCleanup(CollectRecords, ReleaseFailedCollection, &operation);
}

}  // namespace

void GameplayManager::AllocateMilestones() {
    RunCollection(this, RecordAction::AllocateMilestones);
}
void GameplayManager::ResetMilestones() {
    if (field_a4 != 0) {
        RunCollection(this, RecordAction::ResetMilestones);
    }
}
void GameplayManager::AllocateSpeedTraps() {
    RunCollection(this, RecordAction::AllocateSpeedTraps);
}
void GameplayManager::ResetSpeedTraps() {
    if (field_ac != 0) {
        RunCollection(this, RecordAction::ResetSpeedTraps);
    }
}
void GameplayManager::FindBountySpawnPoints() {
    RunCollection(this, RecordAction::FindBountySpawns);
}

unsigned NFS_THISCALL GameplayManager::BountySpawnPointCount(const GameplayManager* manager) {
    return static_cast<const volatile GameplayManager*>(manager)->bountySpawnCount;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005ddaf0, nfs::attrib::GameplayManager::BountySpawnPointCount);
NFS_DIAGNOSTIC_CODE(0x005ddaf0, nfs::attrib::GameplayManager::BountySpawnPointCount);
