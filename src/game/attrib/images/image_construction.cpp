#include "game/attrib/images/chunk_image.h"

#include "game/memory/legacy/memory.h"

namespace nfs::attrib {

ChunkImage* ChunkImage::Initialize(TypeRegistry* types, unsigned,
                                   void* data, unsigned size, void* owner) {
    this->types = types;
    ref_count = 1;
    dep_chunk = nullptr;
    entries = nullptr;
    bound = 0;
    ptr_chunk = nullptr;
    image_base = 0;
    str_chunk = nullptr;
    export_block = nullptr;
    export_count = 0;
    fixed_up = 0;
    unloaded = 0;

    const unsigned begin = reinterpret_cast<unsigned>(data);
    const unsigned end = begin + size;
    for (unsigned address = begin; address < end;) {
        auto* const chunk = reinterpret_cast<SubChunk*>(address);
        switch (chunk->tag) {
            case kTagDepN: dep_chunk = chunk; break;
            case kTagPtrN: ptr_chunk = chunk; break;
            case kTagStrN: str_chunk = chunk; break;
            case kTagExpN: export_block = chunk; break;
            default: break;
        }
        address += chunk->size;
    }

    // Preserve the original missing-StrN fault before allocating the arrays.
    volatile unsigned probe = str_chunk->size;
    static_cast<void>(probe);

    image_base = reinterpret_cast<unsigned>(data);
    import_count = dep_chunk->count;
    export_count = export_block->count;
    const unsigned total = import_count + export_count;

    const unsigned entry_bytes = total * sizeof(ChunkEntry);
    memory::AttributeAllocation::AdjustAccountedBytes(entry_bytes, 1);
    entries = entry_bytes != 0
        ? static_cast<ChunkEntry*>(memory::Alloc(entry_bytes, nullptr))
        : nullptr;
    exports = reinterpret_cast<ChunkEntry*>(
        reinterpret_cast<unsigned>(entries) + import_count * sizeof(ChunkEntry));

    for (unsigned i = 0, offset = 0; i < total; ++i, offset += sizeof(ChunkEntry)) {
        auto* const entry =
            reinterpret_cast<ChunkEntry*>(reinterpret_cast<unsigned>(entries) + offset);

        if (entry != nullptr) {
            entry->object = nullptr;
            entry->owner = nullptr;
            entry->type_index = 0xffffffffu;
            entry->extra = 0;
        }
    }

    const unsigned key_bytes = total * sizeof(unsigned);
    memory::AttributeAllocation::AdjustAccountedBytes(key_bytes, 1);
    keys = key_bytes != 0
        ? static_cast<unsigned*>(memory::Alloc(key_bytes, nullptr))
        : nullptr;
    export_keys = reinterpret_cast<unsigned*>(
        reinterpret_cast<unsigned>(keys) + import_count * sizeof(unsigned));

    const auto* const dep_keys =
        reinterpret_cast<const unsigned*>(dep_chunk + 1);
    for (unsigned i = 0; i < import_count; ++i) {
        keys[i] = dep_keys[i];
    }

    entries[0].extra = size;
    entries[0].object = data;
    entries[0].owner = owner;
    ++bound;

    return this;
}
}  // namespace nfs::attrib
