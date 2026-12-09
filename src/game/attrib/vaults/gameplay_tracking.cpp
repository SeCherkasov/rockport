#include "game/containers/partition_sort.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_entry_refs.h"

#include "core/original.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/database/database.h"
#include "game/attrib/instances/default_value.h"
#include "platform/runtime_cleanup.h"

namespace nfs::race {
void* NFS_THISCALL Subscript_5f5300(void* tree, const unsigned* key);
}

namespace nfs::attrib {
namespace {

struct TrackingOperation {
    GameplayManager* manager;
    CollectionHandle step;
    bool stepArmed;
};

void ReleaseStep(void* payload) {
    auto& operation = *static_cast<TrackingOperation*>(payload);
    if (operation.stepArmed) {
        operation.stepArmed = false;
        operation.step.Release();
    }
}

void BindStep(TrackingOperation& operation, unsigned classKey, unsigned key) {
    operation.step.Initialize(Database::FindCollection(classKey, key), 0, nullptr);
    // Both original maps arm state0 before fallback and state1 afterwards;
    // their two funclets release this same initialized handle.
    operation.stepArmed = true;
    if (operation.step.base == 0) {
        operation.step.base = reinterpret_cast<unsigned>(DefaultValuePtr(8));
    }
}

void ResetTracking(void* payload) {
    auto& operation = *static_cast<TrackingOperation*>(payload);
    auto& manager = *operation.manager;
    manager.Tree98().Clear<stl::Node24>();

    unsigned key = static_cast<Class*>(manager.field_58)->FirstCollectionKey();
    while (key != 0) {
        unsigned flags = 0;
        BindStep(operation, 0xe4c3d904u, key);
        unsigned baseWord;
        __builtin_memcpy(&baseWord,
            reinterpret_cast<const void*>(operation.step.base + 4u), sizeof(baseWord));
        if (baseWord != 2) {
            flags = 1;
        }
        const void* marked = operation.step.ValuePointer(0xab4a196fu, 0);
        if (marked == nullptr) {
            marked = DefaultValuePtr(1);
        }
        if (*static_cast<const unsigned char*>(marked) != 0) {
            flags |= 2;
        }

        auto* const state = static_cast<MilestoneTrackingState*>(
            race::Subscript_5f5300(&manager.Tree98(), &key));
        state->collectionKey = key;
        state->valueBits = 0xbf800000u;
        state->bestBits = 0xbf800000u;
        state->flags = flags;

        // Class storage can change during the attribute/map callbacks.
        key = static_cast<Class*>(manager.field_58)->NextCollectionKey(key);
        ReleaseStep(payload);
    }
}

void RefreshReferences(void* payload) {
    auto& operation = *static_cast<TrackingOperation*>(payload);
    auto& manager = *operation.manager;
    unsigned index = 0;
    if (manager.field_6c == 0) {
        return;
    }
    for (;;) {
        auto* const slots = static_cast<GameplayEntryRefSlot*>(manager.raceData);
        GameplayEntryReferences* const entry = slots[index].entry;
        if (entry != nullptr) {
            entry->flags &= 0xfdu;
            entry->referenceCount = 0;
            GameplayManager::CollectCollectionKeyRefs(&manager, entry, &entry->collection);

            unsigned key = entry->collection.ParentKey();
            while (key != 0) {
                BindStep(operation, 0x5cea9d46u, key);
                GameplayManager::CollectCollectionKeyRefs(&manager, entry, &operation.step);
                key = operation.step.ParentKey();
                ReleaseStep(payload);
            }

            GameplayManager::CollectStreamNames(&manager, entry);
            const unsigned first = reinterpret_cast<unsigned>(entry->references);
            const unsigned last = first + entry->referenceCount * 8u;
            const int ideal = static_cast<int>(last - first) >> 3;
            nfs::containers::PartitionSort::SortGameplayEntries(reinterpret_cast<unsigned char*>(first),
                reinterpret_cast<unsigned char*>(last), ideal);
            entry->flags |= 2u;
        }

        const unsigned count = manager.field_6c;
        ++index;
        if (index >= count) {
            break;
        }
    }
}

}  // namespace

void GameplayManager::ResetMilestoneTracking() {
    TrackingOperation operation;
    operation.manager = this;
    operation.stepArmed = false;
    platform::RunWithRuntimeCleanup(ResetTracking, ReleaseStep, &operation);
}

void GameplayManager::RefreshEntryRefs() {
    TrackingOperation operation;
    operation.manager = this;
    operation.stepArmed = false;
    platform::RunWithRuntimeCleanup(RefreshReferences, ReleaseStep, &operation);
}

}  // namespace nfs::attrib
