#include "game/attrib/collections/array.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/collections/value_lifecycle.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/database/database.h"

#include "core/fill.h"
#include "platform/runtime_cleanup.h"

namespace nfs::anim {
unsigned NFS_THISCALL CountIfSet_4512d0(void* self, unsigned base);
}

namespace nfs::attrib {
namespace {

struct AttributeCopyStep {
    Collection* destination;
    CollectionHandle* handle;
    Collection* source;
    unsigned key;
    bool* phase;
    unsigned nextKey;
    EntryCursor cursor;
    bool armed;
};

void ReleaseCopyCursor(void* payload) {
    auto& step = *static_cast<AttributeCopyStep*>(payload);
    if (step.armed) {
        step.armed = false;
        step.cursor.Release();
    }
}

void CopyAttributeStep(void* payload) {
    auto& step = *static_cast<AttributeCopyStep*>(payload);
    Collection::FindCursor(step.source, &step.cursor, step.handle, step.key);
    // 4597d8 arms state 0 only after FindCursor has completed. Its original
    // funclet 869dd0 releases this cursor, including a throw from NextKey.
    step.armed = true;
    Entry* const selected = step.cursor.entry;
    if (selected != nullptr && (selected->flags & 0x40) == 0) {
        if (step.destination->HasAttribute(step.key)) {
            step.destination->RemoveAttribute(step.key);
        }

        // 459807 reads the cursor's handle base even for a scalar/empty entry.
        const unsigned base = step.cursor.handle->base;
        unsigned count;
        if (!IsOccupied(selected)) {
            count = 0;
        } else if ((selected->flags & kFlagArray) != 0) {
            const unsigned address = selected->payload +
                ((selected->flags & kFlagBaseRelative) != 0 ? base : 0);
            count = reinterpret_cast<const Array*>(address)->Count();
        } else {
            count = 1;
        }
        step.destination->AddAttribute(step.key, count);
        Collection::CopyAttributeValue(step.destination, step.key, step.source);
    }

    step.nextKey = step.source->NextKey(step.key, step.phase);
    // The native state becomes -1 before the normal cursor-count decrement.
    step.armed = false;
    step.cursor.Release();
}

}  // namespace

bool Collection::RemoveAttribute(unsigned key) {
    if (key == 0) {
        return false;
    }
    const unsigned index = TableOf(this)->FindIndex(key);
    if (index >= this->bucket_count) {
        return false;
    }
    Entry* const entry = this->entries + index;
    if (!IsOccupied(entry)) {
        return false;
    }
    // The original tests the entry pointer for null here as well. It is the
    // address of a member of an array that the index is already known to be
    // inside, so it cannot be null; the test is an artefact of the inlined
    // lookup and is left out.

    const unsigned char flags = entry->flags;
    const bool owns = (flags & kFlagOwnsValue) != 0;
    const bool array = (flags & kFlagArray) != 0;
    ValueType* const type =
        database::ValueTypeAt(database::Root(), entry->type_index);

    void* const old = TableOf(this)->Take(entry, this->base, true);

    if ((entry->flags & kFlagBaseRelative) == 0) {
        // The value was ours outright, so it goes away with the entry.
        if (old != nullptr) {
            ValueLifecycle::Destroy(array, old, owns, type);
        }
        return true;
    }

    // A base-relative value sits inside the block of instance data, and the
    // block stays. What has to happen is that the slot goes back to holding
    // what the collection inherits — so look the key up again, now that our own
    // table no longer answers to it, and copy the parent's value down.
    Collection* owner = nullptr;
    Entry* const parent = FindEntry(this, key, &owner);
    if (parent != nullptr) {
        if (array) {
            const Array* source;
            if ((parent->flags & kFlagBaseRelative) != 0) {
                source = reinterpret_cast<const Array*>(owner->base +
                                                        parent->payload);
            } else {
                source = reinterpret_cast<const Array*>(parent->payload);
            }
            static_cast<Array*>(old)->AssignFrom(source);
        } else {
            const unsigned size = type->size;
            const void* source;
            if ((parent->flags & kFlagInline) != 0) {
                source = &parent->payload;
            } else if ((parent->flags & kFlagBaseRelative) != 0) {
                source = reinterpret_cast<const void*>(owner->base +
                                                       parent->payload);
            } else {
                source = reinterpret_cast<const void*>(parent->payload);
            }
            ::nfs::CopyBlock(old, source, size);
        }
        return true;
    }

    // Nothing is inherited either: leave the slot empty.
    //
    // An array is emptied by count alone. Its elements are not destroyed and
    // its storage is not given back — whatever the elements were holding is
    // simply dropped, and DestroyValue is not on this path at all.
    if (array) {
        static_cast<Array*>(old)->Resize(0);
    } else {
        ::nfs::FillBlock(old, 0, type->size);
    }
    return true;
}

bool EntryCursor::ResizeArray(unsigned count) {
    if (this->entry == nullptr) {
        return false;
    }
    if (this->owner == nullptr) {
        return false;
    }
    if (this->owner->data_owner != 0) {
        return false;
    }

    const unsigned char flags = this->entry->flags;
    if ((flags & kFlagArray) == 0) {
        return false;
    }

    Array* array;
    if ((flags & kFlagBaseRelative) != 0) {
        array = reinterpret_cast<Array*>(this->handle->base +
                                         this->entry->payload);
    } else {
        array = reinterpret_cast<Array*>(this->entry->payload);
    }
    array->Resize(count);
    return true;
}

bool Collection::CopyAttributeValue(Collection* destination, unsigned key,
                                     Collection* source) {
    // Both lookups publish into the same scratch owner slot, but the original
    // resolves relative values against the passed collections, not that slot.
    Collection* owner;
    Entry* const sourceEntry = FindEntry(source, key, &owner);
    Entry* const destinationEntry = FindEntry(destination, key, &owner);
    if (sourceEntry == nullptr || destinationEntry == nullptr) {
        return false;
    }

    const unsigned char destinationFlags = destinationEntry->flags;
    if ((destinationFlags & kFlagArray) != 0) {
        const unsigned sourceBase = source->base;
        ::nfs::anim::CountIfSet_4512d0(sourceEntry, sourceBase);
        const unsigned destinationBase = destination->base;
        ::nfs::anim::CountIfSet_4512d0(destinationEntry, destinationBase);

        // The two ignored-result providers precede these fresh flag/payload
        // reads. Their calls are part of the original sequence.
        const unsigned sourceAddress = sourceEntry->payload +
            ((sourceEntry->flags & kFlagBaseRelative) != 0 ? sourceBase : 0);
        const unsigned destinationAddress = destinationEntry->payload +
            ((destinationEntry->flags & kFlagBaseRelative) != 0 ? destinationBase : 0);
        auto* const sourceArray = reinterpret_cast<Array*>(sourceAddress);
        auto* const destinationArray = reinterpret_cast<Array*>(destinationAddress);
        for (unsigned index = 0; index < sourceArray->Count(); ++index) {
            const void* const element = sourceArray->ElementPointer(index);
            destinationArray->CopyElement(index, element);
        }
        return true;
    }

    const void* sourceValue;
    const unsigned char sourceFlags = sourceEntry->flags;
    if ((sourceFlags & kFlagInline) != 0) {
        sourceValue = &sourceEntry->payload;
    } else {
        sourceValue = reinterpret_cast<const void*>(sourceEntry->payload +
            ((sourceFlags & kFlagBaseRelative) != 0 ? source->base : 0));
    }
    void* destinationValue;
    if ((destinationFlags & kFlagInline) != 0) {
        destinationValue = &destinationEntry->payload;
    } else {
        destinationValue = reinterpret_cast<void*>(destinationEntry->payload +
            ((destinationFlags & kFlagBaseRelative) != 0 ? destination->base : 0));
    }
    const unsigned bytes = sourceEntry->ValueSize(source->base);
    ::nfs::CopyBlock(destinationValue, sourceValue, bytes);
    return true;
}

void Collection::CopyAllAttributes(Collection* destination,
        CollectionHandle* handle, Collection* source, bool walkParents) {
    if (source == nullptr) {
        return;
    }
    if (walkParents) {
        CopyAllAttributes(destination, handle, source->parent, walkParents);
    }

    const unsigned bytes = static_cast<Class*>(source->owner_class)->self->instance_size;
    if (bytes != 0) {
        ::nfs::CopyBlock(reinterpret_cast<void*>(destination->base),
                         reinterpret_cast<const void*>(handle->base), bytes);
    }
    if (destination->bucket_count < source->bucket_count &&
        destination->count < source->bucket_count) {
        TableOf(destination)->Reserve(source->bucket_count);
    }

    bool phase = false;
    unsigned key = TableOf(source)->NextKey(~0u);
    if (key == 0) {
        // Reservation can call the allocator: reload the class/default table.
        Class* const described = static_cast<Class*>(source->owner_class)->self;
        key = described->defaults.NextKey(~0u);
        phase = true;
    }
    while (key != 0) {
        AttributeCopyStep step;
        step.destination = destination;
        step.handle = handle;
        step.source = source;
        step.key = key;
        step.phase = &phase;
        step.armed = false;
        platform::RunWithRuntimeCleanup(CopyAttributeStep, ReleaseCopyCursor, &step);
        key = step.nextKey;
    }
}

}  // namespace nfs::attrib
