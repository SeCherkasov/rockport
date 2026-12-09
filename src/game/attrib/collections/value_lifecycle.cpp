#include "game/attrib/collections/value_lifecycle.h"

#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"

namespace nfs::attrib {
namespace {

using DestroyFn = void NFS_THISCALL(void* handler, void* value);

void DestroyOne(void* handler, void* value) {
    void* const* const vtable = *static_cast<void* const* const*>(handler);
    reinterpret_cast<DestroyFn*>(vtable[3])(handler, value);
}

}  // namespace

void ValueLifecycle::Destroy(bool isArray, void* value, bool ownsStorage,
                             const ValueType* type) {
    void* const handler = type->handler;
    if (isArray) {
        auto* const array = static_cast<Array*>(value);
        if (handler != nullptr) {
            // This walk refreshes the shape as well as count after callbacks;
            // Array::DestroyElements instead captures pointer storage once.
            for (unsigned index = 0; index < array->count; ++index) {
                const unsigned stride = array->element_size;
                const unsigned base = kArrayHeaderSize +
                    ((array->flags >> 12) & 8u);
                char* const data = reinterpret_cast<char*>(array) + base;
                void* element;
                if (stride == 0) {
                    element = reinterpret_cast<void**>(data)[index];
                } else {
                    element = data + stride * index;
                }
                DestroyOne(handler, element);
            }
        }
        if (ownsStorage) {
            // Preserve the separate storage release, including its own
            // pointer-element destruction pass.
            Array::ReleaseStorage(array);
        }
        return;
    }
    if (handler != nullptr) {
        DestroyOne(handler, value);
    }
    if (ownsStorage) {
        // The handler may change the descriptor's size before the free.
        memory::FreeAccounted(value, type->size, kValueDataTag);
    }
}

void Collection::DestroyValues() {
    unsigned index = 0;
    while (index < bucket_count && !IsOccupied(&entries[index])) {
        ++index;
    }
    while (index < bucket_count) {
        Entry* const entry = &entries[index];
        if (!IsOccupied(entry)) {
            return;
        }
        const unsigned char entryFlags = entry->flags;
        const bool isArray = (entryFlags & kFlagArray) != 0;
        const bool ownsStorage = (entryFlags & kFlagOwnsValue) != 0;
        char* const root = database::Root();
        const ValueType* const type = database::ValueTypeAt(root, entry->type_index);

        void* value;
        if ((entryFlags & kFlagInline) != 0) {
            value = &entry->payload;
        } else if ((entryFlags & kFlagBaseRelative) != 0) {
            value = reinterpret_cast<void*>(entry->payload + base);
        } else {
            value = reinterpret_cast<void*>(entry->payload);
        }

        // Publish the empty slot before invoking a potentially reentrant handler.
        entry->payload = reinterpret_cast<unsigned>(entry);
        entry->key = 0;
        --count;
        entry->probe = 0;
        if (value != nullptr) {
            ValueLifecycle::Destroy(isArray, value, ownsStorage, type);
        }
        ++index;
        while (index < bucket_count && !IsOccupied(&entries[index])) {
            ++index;
        }
    }
}

}  // namespace nfs::attrib
