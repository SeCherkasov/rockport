#include "game/attrib/database/current_database.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/chunk.h"
#include "game/attrib/database/deferred_destruction.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
namespace detail {

// Both table layouts expose this allocation through their first two words.
// Keep the captured pointer across accounting and allocator callbacks.
void ReleaseCapturedEntryArray(void* entries, unsigned buckets) {
    if (entries == nullptr) {
        return;
    }
    const unsigned size = buckets * sizeof(Entry);
    memory::AttributeAllocation::AdjustAccountedBytes(size, 0);
    if (size != 0) {
        memory::Free(entries, size, nullptr);
    }
}

}  // namespace detail
namespace {

struct ClassDestruction {
    Class* object;
    int stage;
};

void ClearCollectionsAfterFailure(void* payload) {
    auto& operation = *static_cast<ClassDestruction*>(payload);
    operation.object->collections.ClearCollections();
}

void ReleaseDefaultsAfterFailure(void* payload) {
    auto& operation = *static_cast<ClassDestruction*>(payload);
    operation.object->defaults.ReleaseEntries();
}

void UnregisterAfterFailure(void* payload) {
    auto& operation = *static_cast<ClassDestruction*>(payload);
    operation.object->Unregister();
}

void UnwindClass(void* payload) {
    auto& operation = *static_cast<ClassDestruction*>(payload);
    const int stage = operation.stage;
    if (stage < 0) {
        return;
    }
    // Each funclet advances the parent's state before invoking its action.
    // A nested failure must still execute every lower cleanup stage.
    operation.stage = stage - 1;
    switch (stage) {
    case 2:
        platform::RunWithRuntimeCleanup(
            ClearCollectionsAfterFailure, UnwindClass, &operation);
        break;
    case 1:
        platform::RunWithRuntimeCleanup(
            ReleaseDefaultsAfterFailure, UnwindClass, &operation);
        break;
    case 0:
        platform::RunWithRuntimeCleanup(
            UnregisterAfterFailure, UnwindClass, &operation);
        break;
    }
}

void DestroyClass(void* payload) {
    auto& operation = *static_cast<ClassDestruction*>(payload);
    Class* const object = operation.object;
    unsigned* const owner = object->owner;
    object->defaults.count = 0;
    const unsigned references = *owner - 1u;

    // 45c4fb arms state 2 after computing the decrement, before its store.
    operation.stage = 2;
    *owner = references;
    if (references == 0) {
        Destruct(reinterpret_cast<ChunkImage*>(owner));
        memory::AttributeAllocation::AdjustAccountedBytes(sizeof(Class), 0);
        memory::Free(owner, sizeof(Class), nullptr);
    }

    operation.stage = 1;
    object->collections.ClearCollections();

    Entry* const entries = object->defaults.entries;
    operation.stage = 0;
    if (entries != nullptr) {
        detail::ReleaseCapturedEntryArray(entries, object->defaults.bucket_count);
    }

    object->Unregister();
    // The original final unregister still runs in state 0. Disarm only after
    // it returns, so failure there repeats that cleanup exactly once.
    operation.stage = -1;
}

}  // namespace

void EntryTable::ReleaseEntries() {
    Entry* const captured = entries;
    if (captured != nullptr) {
        detail::ReleaseCapturedEntryArray(captured, bucket_count);
    }
}

void IndexTable::ClearCollections() {
    unsigned offset = 0;
    for (unsigned bucket = 0; bucket < bucket_count; ++bucket) {
        if (count == 0) {
            break;
        }
        auto* const slot = reinterpret_cast<IndexEntry*>(
            reinterpret_cast<unsigned char*>(entries) + offset);
        auto* const collection = reinterpret_cast<Collection*>(slot->payload);
        if (collection != reinterpret_cast<Collection*>(slot)) {
            if (collection != nullptr) {
                collection->Destroy();
                memory::AttributeAllocation::AdjustAccountedBytes(sizeof(Collection), 0);
                memory::Free(collection, sizeof(Collection), nullptr);
            }
            // The collection destructor also erases from this table. Keep
            // the original second decrement, including unsigned wrap.
            --count;
        }
        offset += sizeof(IndexEntry);
    }

    unsigned char borrowed;
    __builtin_memcpy(&borrowed, &max_probe, sizeof(borrowed));
    if ((borrowed & 1u) != 0) {
        const unsigned retained = max_probe & 1u;
        count = 0;
        max_probe = retained;
        return;
    }

    // This release deliberately has neither accounting nor a size guard.
    memory::Free(entries, bucket_count * sizeof(IndexEntry), nullptr);
    const unsigned retained = max_probe & 1u;
    entries = nullptr;
    bucket_count = 0;
    count = 0;
    max_probe = retained;
}

void Class::Unregister() {
    auto* const databaseObject = CurrentDatabase();
    const unsigned classKey = key;
    IndexTable* const table = &databaseObject->self->classes;
    table->Erase(table->FindIndex(classKey));
}

void Class::Destroy() {
    ClassDestruction operation{this, -1};
    platform::RunWithRuntimeCleanup(DestroyClass, UnwindClass, &operation);
}

void Class::Delete(Class* receiver) {
    Class* const object = receiver->self;
    if (object != nullptr) {
        object->Destroy();
        memory::AttributeAllocation::AdjustAccountedBytes(sizeof(Class), 0);
        memory::Free(object, sizeof(Class), nullptr);
    }
}

namespace detail {
Class* DeleteClassWithFlags(Class* object, unsigned flags) {
    object->Destroy();
    if ((flags & 1u) != 0) {
        memory::AttributeAllocation::AdjustAccountedBytes(sizeof(Class), 0);
        if (object != nullptr) {
            memory::Free(object, sizeof(Class), nullptr);
        }
    }
    return object;
}
}  // namespace detail
}  // namespace nfs::attrib
