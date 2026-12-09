#include "game/attrib/database/current_database.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {

int NFS_THISCALL Attrib_HashMap_CountSearchCacheLines(
    void* self, unsigned key, unsigned shift);

namespace detail {
void ReleaseCapturedEntryArray(void* entries, unsigned buckets);
}

namespace {

struct CollectionConstruction {
    Collection* object;
    Class* ownerClass;
    Collection* parent;
    unsigned key;
    unsigned capacityHint;
    bool armed;
};

struct CollectionDataConstruction {
    Collection* object;
    const CollectionHeader* header;
    unsigned* dataOwner;
    bool armed;
};

template <class Operation>
void UnwindCollectionConstruction(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    if (!operation.armed) {
        return;
    }
    operation.armed = false;
    Collection* const object = operation.object;
    Entry* const entries = object->entries;
    if (entries != nullptr) {
        detail::ReleaseCapturedEntryArray(entries, object->bucket_count);
    }
}

Collection* DefaultsOf(Collection* collection) {
    Class* const owner = static_cast<Class*>(collection->owner_class)->self;
    return reinterpret_cast<Collection*>(&owner->defaults);
}

void InitializeCollection(void* payload) {
    auto& operation = *static_cast<CollectionConstruction*>(payload);
    Collection* const object = operation.object;
    object->entries = nullptr;
    object->bucket_count = 0;
    object->count = 0;
    object->max_probe = 0;
    object->rotate = 0;
    if (operation.capacityHint != 0) {
        TableOf(object)->Reserve(GrowBuckets(operation.capacityHint - 1u));
    }

    // 458c6c arms only after the initial reservation has returned.
    operation.armed = true;
    object->parent = operation.parent;
    object->owner_class = operation.ownerClass;
    object->base = 0;
    object->ref_count = 1;
    object->name_key = operation.key;
    object->data_owner = 0;
    object->unknown_28 = 0;
    if (operation.parent != nullptr && operation.ownerClass == nullptr) {
        object->owner_class = operation.parent->owner_class;
    }

    static_cast<Class*>(object->owner_class)->AddCollection(object);
    ++static_cast<Class*>(object->owner_class)->ref_count;
    Collection* const parent = object->parent;
    if (parent != nullptr) {
        ++parent->ref_count;
        const unsigned source = object->parent->base;
        object->base = static_cast<Class*>(object->owner_class)->CopyInstanceData(source);
    } else {
        object->base = static_cast<Class*>(object->owner_class)->AllocateInstanceData();
    }
    object->unknown_28 = 0;
    operation.armed = false;
}

void InitializeCollectionData(void* payload) {
    auto& operation = *static_cast<CollectionDataConstruction*>(payload);
    Collection* const object = operation.object;
    const CollectionHeader* const header = operation.header;
    const unsigned buckets = header->buckets;
    const unsigned rotate = header->rotate;
    object->entries = nullptr;
    object->bucket_count = 0;
    object->count = 0;
    object->max_probe = 0;
    object->rotate = static_cast<unsigned short>(rotate);
    if (buckets != 0) {
        TableOf(object)->Reserve(buckets);
    }

    object->parent = nullptr;
    IndexTable* const classes = database::ClassTable();
    const unsigned classKey = header->class_key;
    // 457fee arms before the null-key path as well as the table lookup.
    operation.armed = true;
    object->owner_class = IndexTable::Lookup(classes, classKey);
    object->base = header->base;
    object->ref_count = 1;
    object->name_key = header->name_key;
    object->data_owner = reinterpret_cast<unsigned>(operation.dataOwner);
    object->unknown_28 = 0;
    ++*operation.dataOwner;

    static_cast<Class*>(object->owner_class)->AddCollection(object);
    ++static_cast<Class*>(object->owner_class)->ref_count;
    const unsigned parentKey = header->parent_key;
    if (parentKey != 0) {
        Class* const owner = static_cast<Class*>(object->owner_class);
        object->parent = static_cast<Collection*>(
            IndexTable::Lookup(&owner->self->collections, parentKey));
        // The file constructor deliberately has no missing-parent guard.
        ++object->parent->ref_count;
    }

    const auto* const keys = reinterpret_cast<const unsigned*>(header + 1);
    const auto* const records =
        reinterpret_cast<const CollectionRecord*>(keys + header->key_count);
    unsigned index = 0;
    if (header->record_count != 0) {
        for (;;) {
            const CollectionRecord* const record = records + index;
            if ((record->flags & kFlagInline) != 0) {
                const unsigned typeKey = keys[record->type_slot];
                auto* const databaseObject = CurrentDatabase();
                ValueType probeType = {};
                probeType.key = typeKey;
                probeType.handler = FindValueHandler(typeKey);
                // The singleton is captured before the callback, but its
                // self pointer is read afterwards (4580ed / 45810b).
                char* const root = reinterpret_cast<char*>(databaseObject->self);
                MapNode* found = nullptr;
                Map* const types = database::ValueTypeMap(root);
                MapFind(types, &found, &probeType.key);
                const ValueType* const type = found != types->head
                    ? MapNodeValue(found) : database::ValueTypeAt(root, 0);
                if (type->size <= 4) {
                    *database::kInlineValueBytes += type->size;
                }
            }

            const unsigned base = object->base;
            const unsigned value = record->payload;
            const unsigned typeSlot = record->type_slot;
            const unsigned char flags = record->flags;
            const unsigned typeKey = keys[typeSlot];
            const unsigned key = record->key;
            TableOf(object)->Insert(key, typeKey, value, false, flags, true, base);

            const unsigned measured = static_cast<unsigned>(
                Attrib_HashMap_CountSearchCacheLines(object, record->key, 7));
            const unsigned bytes = *database::kAttributeBytes + measured;
            const unsigned count = *database::kAttributeCount + 1u;
            *database::kAttributeBytes = bytes;
            const unsigned recordCount = header->record_count;
            ++index;
            *database::kAttributeCount = count;
            if (index >= recordCount) {
                break;
            }
        }
    }

    bool phase = false;
    unsigned key = CollectionTableNextKey(object, ~0u);
    if (key == 0) {
        key = CollectionTableNextKey(DefaultsOf(object), ~0u);
        phase = true;
    }
    while (key != 0) {
        Collection* owner = nullptr;
        Entry* const entry = FindEntry(object, key, &owner);
        if (owner == object && entry != nullptr && (entry->flags & kFlagArray) != 0) {
            const unsigned char flags = entry->flags;
            const unsigned typeIndex = entry->type_index;
            char* const root = database::Root();
            unsigned value = entry->payload;
            const unsigned short type = database::ValueTypeAt(root, typeIndex)->index;
            if ((flags & kFlagBaseRelative) != 0) {
                value += object->base;
            }
            auto* const array = reinterpret_cast<Array*>(value);
            array->flags = static_cast<unsigned short>(
                (array->flags & kArrayFlagShiftData) | type);
        }
        key = CollectionNextKey(object, key, &phase);
    }
    operation.armed = false;
}

}  // namespace

Collection* Collection::Initialize(Class* owner, Collection* parentCollection,
                                   unsigned key, unsigned capacityHint) {
    CollectionConstruction operation{
        this, owner, parentCollection, key, capacityHint, false};
    platform::RunWithRuntimeCleanup(InitializeCollection,
        UnwindCollectionConstruction<CollectionConstruction>, &operation);
    return this;
}

Collection* Collection::InitializeFromData(const CollectionHeader* header,
                                           unsigned* dataOwner) {
    CollectionDataConstruction operation{this, header, dataOwner, false};
    platform::RunWithRuntimeCleanup(InitializeCollectionData,
        UnwindCollectionConstruction<CollectionDataConstruction>, &operation);
    return this;
}

}  // namespace nfs::attrib
