#include "game/attrib/database/current_database.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/deferred_destruction.h"
#include "game/attrib/images/chunk_image.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
namespace {

Database* CurrentRoot() {
    return CurrentDatabase()->self;
}

void FreeCounted(void* block, unsigned size) {
    memory::AttributeAllocation::AdjustAccountedBytes(size, 0);
    if (size != 0) {
        memory::Free(block, size, nullptr);
    }
}

void ReleaseClassReference(Class* object) {
    if (object->ref_count > 1) {
        --object->ref_count;
    } else {
        object->ref_count = 0;
        DeferredAttributeDestruction::Enqueue(object, CurrentRoot()->class_queue);
    }
}

struct CollectionDestruction {
    Collection* collection;
    bool entriesArmed;
};

void ReleaseEntriesAfterFailure(void* payload) {
    auto& operation = *static_cast<CollectionDestruction*>(payload);
    if (operation.entriesArmed) {
        operation.entriesArmed = false;
        Collection* const collection = operation.collection;
        Entry* const entries = collection->entries;
        if (entries != nullptr) {
            FreeCounted(entries, collection->bucket_count * sizeof(Entry));
        }
    }
}

void DestroyCollection(void* payload) {
    auto& operation = *static_cast<CollectionDestruction*>(payload);
    Collection* const collection = operation.collection;
    auto* const owner = static_cast<Class*>(collection->owner_class);
    IndexTable* const index = &owner->self->collections;
    const unsigned key = collection->name_key;

    // Original state 0 starts before the index lookup. Its only unwind
    // action is TableFreeEntries, not a second run of this destructor.
    operation.entriesArmed = true;
    index->Erase(index->FindIndex(key));

    ReleaseClassReference(static_cast<Class*>(collection->owner_class));
    if (Collection* const parent = collection->parent) {
        parent->ReleaseReference();
    }
    collection->DestroyValues();

    if (collection->data_owner != 0) {
        reinterpret_cast<ChunkImage*>(collection->data_owner)->ReleaseReference();
    } else if (collection->base != 0) {
        auto* const owner = static_cast<Class*>(collection->owner_class);
        FreeCounted(reinterpret_cast<void*>(collection->base),
                    owner->self->instance_size);
    }

    Entry* const entries = collection->entries;
    // Original state -1 precedes the ordinary entry-array release, after
    // loading its pointer. A failure in that release must not free it twice.
    operation.entriesArmed = false;
    if (entries != nullptr) {
        FreeCounted(entries, collection->bucket_count * sizeof(Entry));
    }
}

}  // namespace

unsigned Collection::ReleaseReference() {
    auto& count = static_cast<volatile Collection*>(this)->ref_count;
    const unsigned references = count;
    if (references > 1) {
        count = references - 1;
        return reinterpret_cast<unsigned>(this);
    }

    count = 0;
    // The final credit is gone before looking up the live queue owner.
    asm volatile("" ::: "memory");
    return DeferredAttributeDestruction::Enqueue(this, CurrentRoot()->queue);
}

void Collection::Destroy() {
    CollectionDestruction operation{this, false};
    platform::RunWithRuntimeCleanup(
        DestroyCollection, ReleaseEntriesAfterFailure, &operation);
}

void Collection::Delete(Collection* collection) {
    if (collection == nullptr) {
        return;
    }
    collection->Destroy();
    FreeCounted(collection, sizeof(Collection));
}

namespace detail {
Collection* DeleteCollectionWithFlags(Collection* collection, unsigned flags) {
    collection->Destroy();
    if ((flags & 1) != 0) {
        memory::AttributeAllocation::AdjustAccountedBytes(sizeof(Collection), 0);
        if (collection != nullptr) {
            memory::Free(collection, sizeof(Collection), nullptr);
        }
    }
    return collection;
}
}  // namespace detail
}  // namespace nfs::attrib
