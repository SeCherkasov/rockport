#include "core/hook.h"
#include "core/opaque.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_class.h"

namespace nfs::attrib {
namespace {

const EntryTable& DefaultsOf(const Collection& collection) {
    return static_cast<const Class*>(collection.owner_class)->self->defaults;
}

// The original tests both occupied and nonnull after locating a bucket.
// Keep the read even when the caller does not need the second table's result.
bool __attribute__((noipa)) Holds(const EntryTable* table, unsigned key) {
    if (key == 0) {
        return false;
    }
    const unsigned index = table->FindIndex(key);
    if (index >= table->bucket_count) {
        return false;
    }
    const Entry* const entry = table->entries + index;
    return IsOccupied(entry) && ::nfs::Opaque(entry) != nullptr;
}

// 0x00459CA0 restarts its scan when both tables run out of keys. It does
// not reach the reserve/copy path while the source collection exists.
void __attribute__((cdecl, noipa)) MergeCollectionAttributes(
    CollectionHandle* destination, CollectionHandle* sourceHandle) {
    Collection* const dest = (destination->flags & kHandleFlagOwnsData) != 0
        ? destination->collection : nullptr;
    Collection* const source = sourceHandle->collection;

    if (source != nullptr) {
        for (;;) {
            bool phase;
            unsigned key;
            do {
                key = TableOf(source)->NextKey(~0u);
                phase = key == 0;
                if (phase) {
                    key = DefaultsOf(*source).NextKey(~0u);
                }
            } while (key == 0);

            do {
                if (!Holds(TableOf(dest), key)) {
                    (void)Holds(&DefaultsOf(*dest), key);
                }
                key = source->NextKey(key, &phase);
            } while (key != 0);
        }
    }

    const EntryTable& defaults = DefaultsOf(*dest);
    const unsigned have = dest->count;
    const unsigned wanted = defaults.count + have;
    if (have < wanted) {
        TableOf(dest)->Reserve(wanted);
    }
    // Native 0x00459D9C reads the handle again after reserving storage.
    const auto* const borrowed = static_cast<const volatile CollectionHandle*>(sourceHandle);
    Collection::CopyAllAttributes(dest, sourceHandle, borrowed->collection, true);
}

}  // namespace

void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer,
                               optimize("no-optimize-sibling-calls")))
Merge_459ca0(CollectionHandle* self, CollectionHandle* handle) {
    MergeCollectionAttributes(self, handle);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00459ca0, nfs::attrib::Merge_459ca0);
NFS_DIAGNOSTIC_CODE(0x00459ca0, nfs::attrib::Merge_459ca0);
