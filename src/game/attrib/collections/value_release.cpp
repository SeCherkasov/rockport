#include "game/attrib/database/current_database.h"
#include "game/attrib/collections/array.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/database/database.h"

namespace nfs::attrib {
namespace {

using ReleaseFn = void NFS_THISCALL(void* handler, void* value);

void ReleaseValue(void* handler, void* value) {
    auto* const vtable = *static_cast<void* const* const*>(handler);
    reinterpret_cast<ReleaseFn*>(vtable[2])(handler, value);
}

void ReleaseArray(void* handler, Array* array) {
    // Both the element shape and count may change during notification.
    for (unsigned index = 0; index < array->count; ++index) {
        ReleaseValue(handler, array->ElementPointer(index));
    }
}

}  // namespace

void Collection::ReleaseValues() {
    CollectionIter it;
    it.Initialize(this);

    while (it.key != 0) {
        Collection* owner = this;
        Entry* const entry = FindEntry(this, it.key, &owner);
        // A miss clears owner. Test it before dereferencing entry.
        if (owner == this) {
            ValueType* const type =
                database::ValueTypeAt(database::Root(), entry->type_index);
            void* const handler = type->handler;
            if (handler != nullptr) {
                const unsigned char flags = entry->flags;
                if ((flags & kFlagArray) != 0) {
                    unsigned address = entry->payload;
                    if ((flags & kFlagBaseRelative) != 0) {
                        address += base;
                    }
                    ReleaseArray(handler, reinterpret_cast<Array*>(address));
                } else if ((flags & kFlagInline) != 0) {
                    ReleaseValue(handler, &entry->payload);
                } else {
                    unsigned address = entry->payload;
                    if ((flags & kFlagBaseRelative) != 0) {
                        address += base;
                    }
                    ReleaseValue(handler, reinterpret_cast<void*>(address));
                }
            }
        }
        it.key = it.collection->NextKey(it.key, &it.phase);
    }

    if (base == 0) {
        return;
    }
    Class* const described = static_cast<Class*>(owner_class)->self;
    unsigned remaining = described->field_count;
    if (remaining == 0) {
        return;
    }
    ClassFieldDesc* field = described->fields;
    do {
        if ((field->flags & kFieldFlagDefaultSuppressed) != 0) {
            ValueType* const type =
                CurrentDatabase()->FindValueType(field->type_key);
            void* const handler = type->handler;
            if (handler != nullptr) {
                // Keep base fresh after prior notifications; descriptors and
                // their count were captured once before this walk.
                void* const value = reinterpret_cast<void*>(base + field->offset);
                if ((field->flags & kFieldFlagArray) != 0) {
                    ReleaseArray(handler, static_cast<Array*>(value));
                } else {
                    ReleaseValue(handler, value);
                }
            }
        }
        ++field;
    } while (--remaining != 0);
}

}  // namespace nfs::attrib
