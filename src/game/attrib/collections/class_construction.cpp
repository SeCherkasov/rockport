#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
namespace {

struct ClassConstruction {
    Class* object;
    const ClassHeader* header;
    unsigned* owner;
    int stage;
};

void ClearCollectionsAfterFailure(void* payload) {
    static_cast<ClassConstruction*>(payload)->object->collections.ClearCollections();
}

void ReleaseDefaultsAfterFailure(void* payload) {
    static_cast<ClassConstruction*>(payload)->object->defaults.ReleaseEntries();
}

void UnregisterAfterFailure(void* payload) {
    static_cast<ClassConstruction*>(payload)->object->Unregister();
}

void UnwindClassConstruction(void* payload) {
    auto& operation = *static_cast<ClassConstruction*>(payload);
    const int stage = operation.stage;
    if (stage < 0) {
        return;
    }
    // 8cbf38: consume each state before invoking its cleanup. A failure in
    // that cleanup must still continue through the lower states.
    operation.stage = stage - 1;
    switch (stage) {
    case 2:
        platform::RunWithRuntimeCleanup(
            ClearCollectionsAfterFailure, UnwindClassConstruction, &operation);
        break;
    case 1:
        platform::RunWithRuntimeCleanup(
            ReleaseDefaultsAfterFailure, UnwindClassConstruction, &operation);
        break;
    case 0:
        platform::RunWithRuntimeCleanup(
            UnregisterAfterFailure, UnwindClassConstruction, &operation);
        break;
    }
}

void InitializeClass(void* payload) {
    auto& operation = *static_cast<ClassConstruction*>(payload);
    Class* const object = operation.object;
    const ClassHeader* const header = operation.header;
    object->Register(header->key, object);

    const unsigned defaultBuckets = header->default_buckets;
    const unsigned rotate = header->rotate;
    operation.stage = 0;
    object->defaults.entries = nullptr;
    object->defaults.bucket_count = 0;
    object->defaults.count = 0;
    object->defaults.max_probe = 0;
    object->defaults.rotate = static_cast<unsigned short>(rotate);
    if (defaultBuckets != 0) {
        object->defaults.Reserve(defaultBuckets);
    }

    const unsigned collectionBuckets = header->collection_buckets;
    operation.stage = 1;
    object->collections.Initialize(collectionBuckets, kCollectionProbeLimit);
    object->instance_size = header->instance_size;
    object->field_count = header->field_count;
    object->fields = header->fields;
    object->owner = operation.owner;
    ++*operation.owner;

    // 45c2db reads the initial count before arming state 2. Later iterations
    // reload both the self pointer and count after the insertion callback.
    unsigned fieldCount = object->self->field_count;
    operation.stage = 2;
    for (unsigned index = 0; index < fieldCount; ++index) {
        Class* const current = object->self;
        const ClassFieldDesc* const field = current->fields + index;
        const unsigned char flags = field->flags;
        if ((flags & kFieldFlagDefaultWanted) != 0 &&
            (flags & kFieldFlagDefaultSuppressed) == 0) {
            const auto entryFlags = static_cast<unsigned char>(
                ((flags & kFieldFlagArray) | 8u) << 1);
            current->defaults.Insert(field->key, field->type_key, field->offset,
                                     false, entryFlags, true, 0);
        }
        fieldCount = object->self->field_count;
    }

    object->unknown_38 = 0;
    operation.stage = -1;
}

}  // namespace

Class* Class::Register(unsigned classKey, Class* receiverSelf) {
    self = receiverSelf;
    key = classKey;
    ref_count = 1;
    IndexTable* const table = database::ClassTable();
    table->Insert(classKey, reinterpret_cast<unsigned>(this), kClassProbeLimit);
    if ((table->max_probe & ~1u) > kClassProbeLimit * 2) {
        table->Reserve(GrowBuckets(table->bucket_count), kClassProbeLimit);
    }
    return this;
}

Class* Class::Initialize(const ClassHeader* header, unsigned* imageOwner) {
    ClassConstruction operation{this, header, imageOwner, -1};
    platform::RunWithRuntimeCleanup(
        InitializeClass, UnwindClassConstruction, &operation);
    return this;
}

bool Class::AddCollection(Collection* collection) {
    IndexTable* const table = &self->collections;
    const bool added = table->Insert(collection->name_key,
        reinterpret_cast<unsigned>(collection), kCollectionProbeLimit);
    if ((table->max_probe & ~1u) > kCollectionProbeLimit * 2) {
        table->Reserve(GrowBuckets(table->bucket_count), kCollectionProbeLimit);
    }
    return added;
}

bool Class::RemoveCollection(const Collection* collection) {
    IndexTable* const table = &self->collections;
    const unsigned index = table->FindIndex(collection->name_key);
    return table->Erase(index) != 0;
}

}  // namespace nfs::attrib
