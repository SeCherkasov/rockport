#include "game/attrib/images/attribute_pack.h"

#include "core/fill.h"
#include "core/original.h"
#include "game/attrib/images/chunk_image.h"
#include "game/attrib/images/image_cache.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::time { long long bGetTicker(); }

namespace nfs::attrib {
int AttributePack::FindEntry(const char* name) const {
    for (int index = 0; index < count; ++index) {
        const char* entryName = reinterpret_cast<const char*>(this) +
            namesOffset + records[index].nameOffset;
        if (str::Compare(name, entryName) == 0) return index;
    }
    return -1;
}

ChunkImage* AttributePack::LoadEntry(const char* entryName, void** copiedData,
                                    unsigned heapFlags) {
    time::bGetTicker();
    const int index = FindEntry(entryName);
    // 66444f uses the record before the header for index -1; do not clamp it.
    auto* const record = reinterpret_cast<AttributePackRecord*>(
        reinterpret_cast<unsigned>(this) + 0x10u + static_cast<unsigned>(index) * 20u);
    char* const file = reinterpret_cast<char*>(this);
    void* const imageData = file + record->imageOffset;
    char name[0x40];
    str::Format(name, reinterpret_cast<const char*>(NFS_AT(rdata_008A8FAC)), entryName);
    void* const data = memory::HeapAlloc(record->dataSize, heapFlags);
    CopyBlock(data, file + record->dataOffset, record->dataSize);
    str::Format(name, reinterpret_cast<const char*>(NFS_AT(rdata_008A3A58)), entryName);
    AttributeBufferCache::Register(name, data, record->dataSize);
    str::Format(name, reinterpret_cast<const char*>(NFS_AT(rdata_008A3A50)), entryName);
    ChunkImage* const image = ChunkImage::Load(name, imageData, record->imageSize);
    if (copiedData != nullptr) *copiedData = data;
    return image;
}
}  // namespace nfs::attrib
