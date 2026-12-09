#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/collections/array.h"
#include "game/attrib/database/database.h"

namespace nfs::attrib {
namespace {

unsigned HandleBase(const EntryCursor* cursor) {
    return cursor->handle != nullptr ? cursor->handle->base : 0;
}

void* ScalarValue(const EntryCursor* cursor, Entry* entry) {
    if ((entry->flags & kFlagInline) != 0) {
        return &entry->payload;
    }
    const unsigned base = (entry->flags & kFlagBaseRelative) != 0
        ? HandleBase(cursor) : 0;
    return reinterpret_cast<void*>(entry->payload + base);
}

void AddCursor(CollectionHandle* handle) {
    if (handle != nullptr) {
        ++handle->cursor_count;
    }
}

void DropCursor(CollectionHandle* handle) {
    if (handle != nullptr) {
        --handle->cursor_count;
    }
}

}  // namespace

EntryCursor* EntryCursor::Initialize(CollectionHandle* source,
                                     Collection* collection, Entry* selected) {
    owner = collection;
    handle = source;
    entry = selected;
    value = nullptr;
    if (selected != nullptr) {
        const unsigned char flags = selected->flags;
        if ((flags & kFlagArray) == 0) {
            if ((flags & kFlagInline) != 0) {
                value = &selected->payload;
            } else {
                const unsigned base = (flags & kFlagBaseRelative) != 0 &&
                    source != nullptr ? source->base : 0;
                value = reinterpret_cast<void*>(selected->payload + base);
            }
        }
    }
    AddCursor(source);
    return this;
}

EntryCursor* EntryCursor::InitializeEmpty() {
    handle = nullptr;
    owner = nullptr;
    entry = nullptr;
    value = nullptr;
    return this;
}

EntryCursor* EntryCursor::CopyFrom(const EntryCursor* source) {
    // Publish each word in order, before taking the copied handle's cursor.
    handle = source->handle;
    owner = source->owner;
    entry = source->entry;
    value = source->value;
    AddCursor(handle);
    return this;
}

EntryCursor* EntryCursor::AssignFrom(const EntryCursor* source) {
    DropCursor(handle);
    return CopyFrom(source);
}

void EntryCursor::Release() {
    // Release does not clear the record: it is also used for embedded data.
    DropCursor(handle);
}

void* EntryCursor::ValuePointer(int index) {
    Entry* const selected = entry;
    if (selected == nullptr) {
        return nullptr;
    }
    if ((selected->flags & kFlagArray) != 0) {
        unsigned address = selected->payload;
        if ((selected->flags & kFlagBaseRelative) != 0) {
            address += HandleBase(this);
        }
        return reinterpret_cast<Array*>(address)->ElementPointer(
            static_cast<unsigned>(index));
    }
    return index == 0 ? ScalarValue(this, selected) : nullptr;
}

unsigned EntryCursor::Count() const {
    const Entry* const selected = entry;
    if (selected == nullptr) {
        return 0;
    }
    const unsigned char flags = selected->flags;
    const bool relative = (flags & kFlagBaseRelative) != 0;
    if (!relative && selected->payload == reinterpret_cast<unsigned>(selected)) {
        return 0;
    }
    if ((flags & kFlagArray) == 0) {
        return 1;
    }
    const unsigned address = selected->payload + (relative ? HandleBase(this) : 0);
    return reinterpret_cast<const Array*>(address)->count;
}

bool EntryCursor::HasEntry() const {
    return entry != nullptr;
}

unsigned EntryCursor::TypeKey() const {
    const Entry* const selected = entry;
    if (selected == nullptr) {
        return 0;
    }
    return database::ValueTypeAt(database::Root(), selected->type_index)->key;
}

EntryCursor* Collection::FindCursor(Collection* receiver, EntryCursor* result,
                                   CollectionHandle* handle, unsigned key) {
    Collection* foundOwner;
    Entry* const selected = FindEntry(receiver, key, &foundOwner);
    EntryCursor temporary;
    if (selected != nullptr) {
        temporary.Initialize(handle, foundOwner, selected);
    } else {
        temporary.InitializeEmpty();
    }
    result->CopyFrom(&temporary);
    temporary.Release();
    return result;
}

EntryCursor* CollectionHandle::FindCursor(EntryCursor* result, unsigned key) {
    EntryCursor temporary;
    if (collection != nullptr) {
        Collection::FindCursor(collection, &temporary, this, key);
    } else {
        temporary.InitializeEmpty();
    }
    result->CopyFrom(&temporary);
    temporary.Release();
    return result;
}

bool CollectionHandle::TryFindCursor(unsigned key, EntryCursor* result) {
    if (collection == nullptr) {
        // A missing collection leaves the caller's cursor unchanged.
        return false;
    }
    EntryCursor temporary;
    Collection::FindCursor(collection, &temporary, this, key);
    result->AssignFrom(&temporary);
    temporary.Release();
    return result->HasEntry();
}

}  // namespace nfs::attrib
