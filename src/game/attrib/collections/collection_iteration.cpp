#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_class.h"

namespace nfs::attrib {
namespace {

const EntryTable* DefaultsOf(const Collection* collection) {
    return &static_cast<const Class*>(collection->owner_class)->self->defaults;
}

bool FindBucket(const EntryTable* table, unsigned key, unsigned* index) {
    *index = table->FindIndex(key);
    return *index < table->bucket_count && IsOccupied(table->entries + *index);
}

}  // namespace

unsigned EntryTable::NextKey(unsigned index) const {
    // UINT_MAX starts at bucket zero through unsigned wraparound.
    ++index;
    const unsigned buckets = bucket_count;
    while (index < buckets && !IsOccupied(entries + index)) {
        ++index;
    }
    return index < buckets ? entries[index].key : 0;
}

unsigned Collection::NextKey(unsigned key, bool* phase) const {
    if (!*phase) {
        unsigned index;
        const auto* const own = reinterpret_cast<const EntryTable*>(this);
        if (FindBucket(own, key, &index)) {
            const unsigned next = own->NextKey(index);
            if (next != 0) {
                return next;
            }
        }
        *phase = true;
        return DefaultsOf(this)->NextKey(~0u);
    }
    const EntryTable* const defaults = DefaultsOf(this);
    unsigned index;
    return FindBucket(defaults, key, &index) ? defaults->NextKey(index) : 0;
}

CollectionIter* CollectionIter::Initialize(Collection* source) {
    key = 0;
    collection = source;
    phase = false;
    const unsigned first = TableOf(source)->NextKey(~0u);
    if (first != 0) {
        phase = false;
        key = first;
        return this;
    }
    const unsigned fallback = DefaultsOf(source)->NextKey(~0u);
    phase = true;
    key = fallback;
    return this;
}

bool CollectionIter::Advance() {
    if (key == 0) {
        return false;
    }
    key = collection->NextKey(key, &phase);
    return key != 0;
}

CollectionIter* CollectionHandle::Begin(CollectionIter* result) {
    return result->Initialize(collection);
}

}  // namespace nfs::attrib
