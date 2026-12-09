#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/collections/array.h"
#include "game/attrib/database/attribute_class.h"

namespace nfs::attrib {
unsigned EntryTable::NextOccupiedSlot(unsigned slot) const {
    const unsigned buckets = bucket_count;
    unsigned next = slot + 1u;
    while (next < buckets) {
        if (IsOccupied(entries + next)) {
            break;
        }
        ++next;
    }
    return next;
}

Entry* EntryTable::FindOwnEntry(unsigned key) const {
    if (key == 0) {
        return nullptr;
    }
    const unsigned index = FindIndex(key);
    if (index >= bucket_count) {
        return nullptr;
    }
    Entry* const entry = &entries[index];
    return IsOccupied(entry) ? entry : nullptr;
}

unsigned EntryTable::FindIndex(unsigned key) const {
    if (count == 0 || key == 0) {
        return bucket_count;
    }
    const unsigned rotation = rotate;
    const unsigned buckets = bucket_count;
    if (buckets == 0) {
        // Retain the existing protection for an unallocated table.
        return 0;
    }
    const Entry* const slots = entries;
    unsigned bucket = RotateLeft(key, rotation) % buckets;
    const unsigned probe = slots[bucket].probe;
    for (unsigned walked = 0; walked < probe; ++walked) {
        if (EntryKey(slots + bucket) == key) {
            break;
        }
        // The initial remainder and every wrap keep bucket below buckets.
        // Advancing one slot therefore needs no further division.
        if (++bucket == buckets) bucket = 0;
    }
    return EntryKey(slots + bucket) == key ? bucket : buckets;
}

Entry* Collection::FindEntry(Collection* receiver, unsigned key,
                              Collection** owner) {
    for (Collection* current = receiver; current != nullptr;
         current = current->parent) {
        if (Entry* const selected = TableOf(current)->FindOwnEntry(key)) {
            *owner = current;
            return selected;
        }
    }
    if (receiver != nullptr && receiver->base != 0) {
        auto* const described = static_cast<Class*>(receiver->owner_class)->self;
        if (Entry* const selected = described->defaults.FindOwnEntry(key)) {
            // Class defaults use the original collection's instance base.
            *owner = receiver;
            return selected;
        }
    }
    *owner = nullptr;
    return nullptr;
}

void* Collection::ValuePointer(Collection* receiver, unsigned key, int index) {
    Collection* owner;
    Entry* const selected = FindEntry(receiver, key, &owner);
    if (selected == nullptr) {
        return nullptr;
    }
    const unsigned char flags = selected->flags;
    if ((flags & kFlagArray) != 0) {
        const unsigned address = selected->payload +
            ((flags & kFlagBaseRelative) != 0 ? owner->base : 0);
        return reinterpret_cast<Array*>(address)->ElementPointer(
            static_cast<unsigned>(index));
    }
    // Unlike EntryCursor, the collection scalar accessor ignores index.
    if ((flags & kFlagInline) != 0) {
        return &selected->payload;
    }
    return reinterpret_cast<void*>(selected->payload +
        ((flags & kFlagBaseRelative) != 0 ? owner->base : 0));
}

void* CollectionHandle::ValuePointer(unsigned key, int index) const {
    return collection != nullptr ? Collection::ValuePointer(collection, key, index)
                                  : nullptr;
}

}  // namespace nfs::attrib
