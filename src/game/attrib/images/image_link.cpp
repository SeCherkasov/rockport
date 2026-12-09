#include "game/attrib/images/chunk_image.h"

namespace nfs::attrib {
namespace {

using LoadFn = void NFS_THISCALL(void* handler, ChunkImage* image,
                                 unsigned* type_key, unsigned* key,
                                 const char* name, void* data, unsigned size);

using ReleaseFn = void NFS_THISCALL(void* owner, unsigned key, void* data,
                                    unsigned size);

inline void* VtableSlot0(void* object) {
    return (*static_cast<void* const* const*>(object))[0];
}

// File linking uses lower_bound without an equality check: only end() is a miss.
unsigned FindType(const TypeRegistry* types, unsigned type_key) {
    TypeEntry* const items = types->items;
    TypeEntry* const last = items + types->count;

    TypeEntry* first = items;
    int rest = static_cast<int>(last - first);
    while (rest > 0) {
        const int half = rest / 2;
        if (first[half].key < type_key) {
            first += half + 1;
            rest -= half + 1;
        } else {
            rest = half;
        }
    }

    if (first >= last) {
        return 0xffffffffu;
    }
    return static_cast<unsigned>(first - items);
}

bool ApplyOne(ChunkImage* self, const Relocation* record, unsigned* base) {
    auto* const target = reinterpret_cast<unsigned*>(*base + record->offset);

    switch (record->opcode) {
        case 1:
        case 5:
            *target = 0;
            return true;

        case 2:
            *base = reinterpret_cast<unsigned>(self->entries[record->index].object);
            return true;

        case 3:
            *target = reinterpret_cast<unsigned>(self->entries[record->index].object) +
                      record->value;
            return true;

        case 4: {
            auto* const other =
                static_cast<ChunkImage*>(self->entries[record->index].object);
            unsigned* const first = other->export_keys;
            unsigned* const last = first + other->export_count;

            unsigned* found = first;
            while (found != last && *found != record->value) {
                ++found;
            }

            const unsigned index = static_cast<unsigned>(found - first);
            if (index < other->export_count) {
                *target = reinterpret_cast<unsigned>(other->exports[index].object);
            } else {
                *target = 0;
            }
            return true;
        }

        default:
            return false;
    }
}
}  // namespace

void ChunkImage::Link() {
    ChunkImage* const self = this;
    unsigned base = 0;
    const auto* record = reinterpret_cast<const Relocation*>(
        reinterpret_cast<char*>(self->ptr_chunk) + 8);
    while (ApplyOne(self, record, &base)) {
        ++record;
    }

    SubChunk* const block = self->export_block;
    const char* const strings =
        reinterpret_cast<const char*>(DiskExports(block)) +
        self->export_count * sizeof(DiskExport);
    self->export_block = nullptr;

    DiskExport* entry = DiskExports(block);
    for (unsigned index = 0; index < self->export_count; ++index, ++entry) {
        const TypeRegistry* const types = self->types;
        const unsigned type_index = FindType(types, entry->type_key);
        self->exports[index].type_index = type_index;

        if (type_index >= types->count) {
            continue;
        }
        void* const handler = types->items[type_index].handler;
        if (handler == nullptr) {
            continue;
        }

        self->export_keys[index] = entry->key;

        reinterpret_cast<LoadFn*>(VtableSlot0(handler))(
            handler, self,
            &entry->type_key, &entry->key,
            strings + entry->name_offset,
            reinterpret_cast<void*>(self->image_base + entry->data_offset),
            entry->size);
    }

    ChunkEntry* const own = self->entries;
    if (own->object != nullptr) {
        void* const owner = own->owner;
        reinterpret_cast<ReleaseFn*>(VtableSlot0(owner))(owner, self->keys[0],
                                                         own->object, own->extra);
    }
    own->extra = 0;
    own->object = nullptr;
    own->owner = nullptr;

    self->dep_chunk = nullptr;
    self->ptr_chunk = nullptr;
    self->fixed_up = 1;
}
}  // namespace nfs::attrib

