#include "game/attrib/database/current_database.h"
#include "game/attrib/images/chunk_image.h"

#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"

namespace nfs::attrib {
namespace {

inline void* VtableSlot(void* object, unsigned index) {
    return (*static_cast<void* const* const*>(object))[index];
}

using UnloadFn = void NFS_THISCALL(void* handler, ChunkImage* image,
                                   unsigned* type_key, unsigned* key);

using ReleaseFn = void NFS_THISCALL(void* owner, unsigned key, void* data,
                                    unsigned size);

void ForEachExport(ChunkImage* self, unsigned slot) {
    unsigned index = self->export_count;
    while (index != 0) {
        --index;

        const TypeRegistry* const types = self->types;
        const unsigned type_index = self->exports[index].type_index;

        if (type_index >= types->count) {
            continue;
        }
        void* const handler = types->items[type_index].handler;
        if (handler == nullptr) {
            continue;
        }

        unsigned type_key = TypeKeyOf(types, type_index);
        reinterpret_cast<UnloadFn*>(VtableSlot(handler, slot))(
            handler, self, &type_key, &self->export_keys[index]);
    }
}
}  // namespace

void ChunkImage::NotifyUnload() {
    ForEachExport(this, 2);
}

void ChunkImage::Unload() {
    NotifyUnload();
    ForEachExport(this, 3);
    // Deferred objects must survive both notification passes.
    CurrentDatabase()->Flush();
    unloaded = 1;
    for (unsigned index = 1; index < import_count; ++index) {
        ChunkEntry* const slot = &entries[index];
        if (slot->object != nullptr) {
            void* const owner = slot->owner;
            reinterpret_cast<ReleaseFn*>(VtableSlot(owner, 0))(
                owner, keys[index], slot->object, slot->extra);
        }
        slot->extra = 0;
        slot->object = nullptr;
        slot->owner = nullptr;
    }
}

void ChunkImage::Destroy() {
    if (fixed_up != 0 && unloaded == 0) {
        Unload();
    }

    // 45c396 probes exports before freeing either table, even though its
    // boolean result is discarded. Keep the loads and their fault boundary.
    const unsigned exportCount = export_count;
    if (exportCount != 0) {
        ChunkEntry* const exported = exports;
        for (unsigned index = 0; index < exportCount; ++index) {
            if (*reinterpret_cast<void* volatile*>(&exported[index].object) != nullptr) {
                break;
            }
        }
    }
    const unsigned entry_bytes =
        (import_count + exportCount) * sizeof(ChunkEntry);
    memory::AttributeAllocation::AdjustAccountedBytes(entry_bytes, 0);
    if (entries != nullptr && entry_bytes != 0) {
        memory::Free(entries, entry_bytes, nullptr);
    }

    const unsigned key_bytes =
        (import_count + export_count) * sizeof(unsigned);
    memory::AttributeAllocation::AdjustAccountedBytes(key_bytes, 0);
    if (keys != nullptr && key_bytes != 0) {
        memory::Free(keys, key_bytes, nullptr);
    }
}

ChunkImage* ChunkImage::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1) != 0) {
        memory::AttributeAllocation::AdjustAccountedBytes(sizeof(ChunkImage), 0);
        if (this != nullptr) {
            memory::Free(this, sizeof(ChunkImage), nullptr);
        }
    }
    return this;
}

bool ChunkImage::ReleaseReference() {
    if (--ref_count != 0) {
        return false;
    }
    Destroy();
    memory::AttributeAllocation::AdjustAccountedBytes(sizeof(ChunkImage), 0);
    memory::Free(this, sizeof(ChunkImage), nullptr);
    return true;
}
}  // namespace nfs::attrib
