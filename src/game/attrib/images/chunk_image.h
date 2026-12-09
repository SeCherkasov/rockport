#pragma once

#include "core/original.h"
#include "game/attrib/images/chunk_format.h"
#include "game/attrib/types/type_registry.h"

namespace nfs::attrib {

struct ChunkEntry {
    void* object;
    void* owner;
    unsigned type_index;
    unsigned extra;
};
static_assert(sizeof(ChunkEntry) == 0x10);

// Imports and exports share both arrays. Slot zero owns the source buffer;
// public import indices start at physical slot one.
struct ChunkImage {
    unsigned ref_count;
    TypeRegistry* types;
    SubChunk* dep_chunk;
    ChunkEntry* entries;
    unsigned* keys;
    unsigned import_count;
    unsigned bound;
    SubChunk* ptr_chunk;
    unsigned image_base;
    SubChunk* str_chunk;
    SubChunk* export_block;
    ChunkEntry* exports;
    unsigned* export_keys;
    unsigned export_count;
    unsigned char fixed_up;
    unsigned char unloaded;
    unsigned char pad_3a[2];

    unsigned* GetImports(unsigned* count);
    bool HasImport(unsigned index) const;
    unsigned ExportCount() const;
    unsigned ExportKey(unsigned index) const;
    void* ExportObject(unsigned index) const;
    unsigned ExportExtra(unsigned index) const;
    unsigned ExportTypeKey(unsigned index) const;
    void SetExport(const unsigned* key, void* object, unsigned extra);
    void BindImport(unsigned index, void* data, unsigned size, void* owner);
    ChunkImage* Initialize(TypeRegistry* registry, unsigned nameKey,
                           void* data, unsigned size, void* owner);
    bool HasUnboundImports() const;
    bool NoExportsResolved() const;
    const char* ImportName(unsigned index) const;
    void Link();
    void NotifyUnload();
    void Unload();
    void Destroy();
    ChunkImage* Delete(unsigned flags);
    bool ReleaseReference();
    static ChunkImage* Load(const char* name, void* data, unsigned size);
};
static_assert(sizeof(ChunkImage) == 0x3c);
static_assert(__builtin_offsetof(ChunkImage, entries) == 0x0c);
static_assert(__builtin_offsetof(ChunkImage, exports) == 0x2c);
static_assert(__builtin_offsetof(ChunkImage, fixed_up) == 0x38);

}  // namespace nfs::attrib
