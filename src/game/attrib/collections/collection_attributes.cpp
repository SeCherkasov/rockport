#include "game/attrib/collections/collection.h"
#include "game/attrib/collections/array.h"
#include "game/attrib/database/attribute_class.h"
#include "core/fill.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"

namespace nfs::attrib {

unsigned Entry::ValueSize(unsigned base) const {
    const unsigned char entryFlags = flags;
    const bool relative = (entryFlags & kFlagBaseRelative) != 0;
    if (!relative && payload == reinterpret_cast<unsigned>(this)) {
        return 0;
    }
    if ((entryFlags & kFlagArray) != 0) {
        const unsigned address = payload + (relative ? base : 0u);
        return reinterpret_cast<const Array*>(address)->element_size;
    }
    return database::ValueTypeAt(database::Root(), type_index)->size;
}

bool Collection::HasAttribute(unsigned key) {
    if (key != 0) {
        const unsigned index = TableOf(this)->FindIndex(key);
        if (index < bucket_count && IsOccupied(entries + index)) {
            return true;
        }
    }
    auto* const defaults = &static_cast<Class*>(owner_class)->self->defaults;
    if (key != 0) {
        const unsigned index = defaults->FindIndex(key);
        if (index < defaults->bucket_count &&
            IsOccupied(defaults->entries + index)) {
            return true;
        }
    }
    return false;
}

bool Collection::AddAttribute(unsigned key, unsigned elementCount) {
    if (HasAttribute(key)) {
        return false;
    }
    Class* const described = static_cast<Class*>(owner_class)->self;
    ClassFieldDesc* const fields = described->fields;
    auto* const last = reinterpret_cast<ClassFieldDesc*>(
        reinterpret_cast<unsigned>(fields) +
        described->field_count * sizeof(ClassFieldDesc));
    ClassFieldDesc* const field = ClassFieldDesc::LowerBound(fields, last, &key);
    if (field >= last || field == nullptr) {
        return false;
    }
    // Deliberately no equality check: the original uses lower_bound directly.
    if ((field->flags & kFieldFlagArray) != 0) {
        Array* const array = Array::Create(field->type_key, elementCount);
        const bool inserted = TableOf(this)->Insert(key, field->type_key,
            reinterpret_cast<unsigned>(array), true,
            kFlagOwnsValue | kFlagArray, false, base);
        if (!inserted) {
            Array::ReleaseStorage(array);
        }
        return inserted;
    }
    void* value = nullptr;
    unsigned char entryFlags = kFlagInline;
    if (field->size > 4) {
        value = memory::AllocAccounted(field->size, kValueDataTag);
        entryFlags = kFlagOwnsValue;
        if (value != nullptr) {
            FillBlock(value, 0, field->size);
        }
    }
    const bool inserted = TableOf(this)->Insert(key, field->type_key,
        reinterpret_cast<unsigned>(value), true, entryFlags, false, base);
    if (!inserted && (entryFlags & kFlagOwnsValue) != 0) {
        memory::FreeAccounted(value, field->size, kValueDataTag);
    }
    return inserted;
}

}  // namespace nfs::attrib
