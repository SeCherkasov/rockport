#include "game/attrib/database/current_database.h"
#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
namespace {
constexpr unsigned kDefaultCollectionKey = 0xeec2271au;
unsigned EntryKey(const IndexEntry* entry) {
    return entry->payload == reinterpret_cast<unsigned>(entry) ? 0u : entry->key;
}
bool IsFree(const IndexEntry* entry) {
    return entry->payload == reinterpret_cast<unsigned>(entry);
}
}

unsigned IndexTable::FindIndex(unsigned key) const {
    const unsigned buckets = this->bucket_count;

    // The original divides by bucket_count without checking it, which is safe
    // for it because an empty table is caught by the count above. Returning
    // "not found" keeps that unreachable path from being a division by zero.
    if (this->count == 0 || buckets == 0) {
        return buckets;
    }

    IndexEntry* const entries = this->entries;
    unsigned index = key % buckets;

    // Probing never runs further than the starting bucket says it may.
    const unsigned limit = entries[index].probe;
    for (unsigned step = 0; step < limit; ++step) {
        if (EntryKey(&entries[index]) == key) {
            break;
        }
        // index is below the nonzero bucket count, including after a wrap.
        if (++index == buckets) index = 0;
    }
    return EntryKey(&entries[index]) == key ? index : buckets;
}

unsigned IndexTable::NextKey(unsigned index) const {
    const unsigned buckets = this->bucket_count;
    for (unsigned next = index + 1; next < buckets; ++next) {
        IndexEntry* const entry = &this->entries[next];
        if (!IsFree(entry)) {
            return entry->key;
        }
    }
    return 0;
}

void* IndexTable::LookupStoredKey(unsigned key) const {
    const unsigned index = FindIndex(key);
    if (index >= bucket_count) { return nullptr; }
    IndexEntry* const entry = &entries[index];
    return IsFree(entry) ? nullptr : reinterpret_cast<void*>(entry->payload);
}
void* IndexTable::Lookup(const IndexTable* table, unsigned key) {
    if (key == 0) { return nullptr; }
    return table->LookupStoredKey(key);
}
unsigned IndexTable::NextKeyAfter(unsigned key) const {
    const unsigned index = FindIndex(key);
    if (index >= bucket_count || IsFree(&entries[index])) { return 0; }
    return NextKey(index);
}
Class* Database::FindClass(Database* database, unsigned classKey) {
    if (classKey == 0) { return nullptr; }
    return static_cast<Class*>(database->self->classes.LookupStoredKey(classKey));
}
Collection* Class::FindCollection(Class* object, unsigned collectionKey) {
    if (collectionKey == 0) { return nullptr; }
    return static_cast<Collection*>(object->self->collections.LookupStoredKey(collectionKey));
}
ClassFieldDesc* Class::FindFieldAtOrAfter(unsigned key) const {
    Class* const description = self;
    ClassFieldDesc* const first = description->fields;
    ClassFieldDesc* const last = first + description->field_count;
    ClassFieldDesc* const found = ClassFieldDesc::LowerBound(first, last, &key);
    return found < last ? found : nullptr;
}
unsigned Class::FieldCount() const {
    return self->field_count;
}
unsigned Class::FirstFieldKey() const {
    Class* const description = self;
    return description->field_count != 0 ? description->fields->key : 0;
}
unsigned Class::NextFieldKey(unsigned key) const {
    Class* const description = self;
    ClassFieldDesc* const first = description->fields;
    ClassFieldDesc* const last = first + description->field_count;
    ClassFieldDesc* const found = ClassFieldDesc::LowerBound(first, last, &key);
    Class* const refreshed = self;
    const unsigned index = static_cast<unsigned>(static_cast<int>(
        reinterpret_cast<unsigned>(found) - reinterpret_cast<unsigned>(first)) >> 4) + 1u;
    return index < refreshed->field_count ? refreshed->fields[index].key : 0;
}
Collection* Class::FindCollectionOrDefault(unsigned collectionKey) {
    IndexTable* const table = &self->collections;
    if (collectionKey != 0) {
        if (void* found = table->LookupStoredKey(collectionKey)) {
            return static_cast<Collection*>(found);
        }
    }
    return static_cast<Collection*>(table->LookupStoredKey(kDefaultCollectionKey));
}
Collection* Database::FindCollection(unsigned classKey, unsigned collectionKey) {
    Class* const object = FindClass(CurrentDatabase(), classKey);
    if (object == nullptr) { return nullptr; }
    return Class::FindCollection(object, collectionKey);
}
Collection* Database::FindCollectionOrDefault(unsigned classKey, unsigned collectionKey) {
    Class* const object = FindClass(CurrentDatabase(), classKey);
    if (object == nullptr) { return nullptr; }
    return object->FindCollectionOrDefault(collectionKey);
}
unsigned Class::CollectionCount() const {
    return self->collections.count;
}
unsigned Class::FirstCollectionKey() const {
    return self->collections.NextKey(~0u);
}
unsigned Class::NextCollectionKey(unsigned key) const {
    return self->collections.NextKeyAfter(key);
}
unsigned Database::NextClassKey(unsigned key) const {
    return self->classes.NextKeyAfter(key);
}
}  // namespace nfs::attrib
