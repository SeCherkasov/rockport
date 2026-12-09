#include "game/attrib/images/chunk_image.h"

namespace nfs::attrib {

unsigned* ChunkImage::GetImports(unsigned* count) {
    *count = import_count - 1u;
    return keys + 1;
}

bool ChunkImage::HasImport(unsigned index) const { return keys[index + 1u] != 0; }
unsigned ChunkImage::ExportCount() const { return export_count; }
unsigned ChunkImage::ExportKey(unsigned index) const { return export_keys[index]; }
void* ChunkImage::ExportObject(unsigned index) const { return exports[index].object; }
unsigned ChunkImage::ExportExtra(unsigned index) const { return exports[index].extra; }

unsigned ChunkImage::ExportTypeKey(unsigned index) const {
    if (export_block != nullptr) {
        return DiskExports(export_block)[index].type_key;
    }
    return TypeKeyOf(types, exports[index].type_index);
}

void ChunkImage::SetExport(const unsigned* key, void* object, unsigned extra) {
    unsigned index = 0;
    while (index < export_count && export_keys[index] != *key) {
        ++index;
    }
    // The original writes the last import when the key is missing.
    const unsigned slot = index < export_count ? index : ~0u;
    auto* const target = reinterpret_cast<ChunkEntry*>(
        reinterpret_cast<unsigned>(exports) + slot * sizeof(ChunkEntry));
    target->extra = extra;
    target->object = object;
    target->owner = nullptr;
}

void ChunkImage::BindImport(unsigned index, void* data, unsigned size, void* owner) {
    ChunkEntry& slot = entries[index + 1u];
    if (slot.object == nullptr) {
        ++bound;
    }
    slot.extra = size;
    slot.object = data;
    slot.owner = owner;
}

bool ChunkImage::HasUnboundImports() const { return bound < import_count; }

bool ChunkImage::NoExportsResolved() const {
    const unsigned count = export_count;
    const ChunkEntry* entry = exports;
    for (unsigned index = 0; index < count; ++index, ++entry) {
        if (entry->object != nullptr) {
            return false;
        }
    }
    return true;
}

const char* ChunkImage::ImportName(unsigned index) const {
    SubChunk* const dep = dep_chunk;
    const unsigned count = dep->count;
    const auto* const offsets = reinterpret_cast<const unsigned*>(dep + 1) + count;
    const char* const names = reinterpret_cast<const char*>(dep + 1) + count * 8u;
    return names + offsets[index + 1u];
}

}  // namespace nfs::attrib
