#include "game/attrib/images/chunk_image.h"
#include "game/attrib/images/image_cache.h"
#include "game/attrib/images/image_cache_storage.h"

#include "core/hash.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/copy.h"

namespace nfs::attrib {

void NFS_THISCALL BufferOwnerRelease(void*, unsigned, void*, unsigned);
void NFS_THISCALL OwnerRelease(void*, unsigned, void*, unsigned);

namespace {

using ImportRelease = void NFS_THISCALL(void*, unsigned, void*, unsigned);
struct ImageImportOwner {
    ImportRelease* const* vtable;
};
static_assert(sizeof(ImageImportOwner) == 4);


#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
NFS_COPY_RDATA(0x008A8C2C)
ImportRelease* const bufferOwnerVtable[] = {&BufferOwnerRelease};
NFS_COPY_RDATA(0x008A8948)
ImportRelease* const imageOwnerVtable[] = {&OwnerRelease};

NFS_COPY_DATA(0x008F8328)
constinit ImageImportOwner bufferOwner{bufferOwnerVtable};
NFS_COPY_DATA(0x008F832C)
constinit ImageImportOwner imageOwner{imageOwnerVtable};
#else
constexpr auto BufferOwnerAddress = 0x008f8328u;
constexpr auto ImageOwnerAddress = 0x008f832cu;
#endif

void* BufferOwner() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &bufferOwner;
#else
    return reinterpret_cast<void*>(BufferOwnerAddress);
#endif
}

void* ImageOwner() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &imageOwner;
#else
    return reinterpret_cast<void*>(ImageOwnerAddress);
#endif
}

struct ImageConstruction {
    ChunkImage* allocation;
    ChunkImage* image;
    unsigned key;
    void* data;
    unsigned size;
    bool armed;
};

void ConstructImage(void* payload) {
    auto& operation = *static_cast<ImageConstruction*>(payload);
    ChunkImage* image = operation.allocation;
    if (image != nullptr) {
        TypeRegistry* const types = TypeRegistry::Acquire();
        image = image->Initialize(types, operation.key, operation.data,
                                   operation.size, BufferOwner());
    }
    operation.image = image;
    // 6640ff disarms before import binding, linking and cache publication.
    operation.armed = false;
}

void ReleaseFailedImage(void* payload) {
    auto& operation = *static_cast<ImageConstruction*>(payload);
    if (!operation.armed) {
        return;
    }
    operation.armed = false;
    memory::AttributeAllocation::AdjustAccountedBytes(sizeof(ChunkImage), 0);
    if (operation.allocation != nullptr) {
        memory::Free(operation.allocation, sizeof(ChunkImage), nullptr);
    }
}

}  // namespace

ChunkImage* ChunkImage::Load(const char* name, void* data, unsigned size) {
    const unsigned key = HashString(name);
    if (ChunkImage** cached = AttributeImageCache::Find(key)) {
        return *cached;
    }
    AttributeBufferCache::RegisterReference(name, data, size);

    memory::AttributeAllocation::AdjustAccountedBytes(sizeof(ChunkImage), 1);
    auto* const allocation =
        static_cast<ChunkImage*>(memory::Alloc(sizeof(ChunkImage), nullptr));
    ImageConstruction operation{allocation, nullptr, key, data, size, true};
    platform::RunWithRuntimeCleanup(ConstructImage, ReleaseFailedImage, &operation);
    ChunkImage* const image = operation.image;

    unsigned count = 0;
    unsigned* const importKeys = image->GetImports(&count);
    for (unsigned index = 0; index < count; ++index) {
        unsigned importKey = importKeys[index];
        if (!image->HasImport(index)) {
            continue;
        }
        if (ChunkImage** importedImage = AttributeImageCache::Find(importKey)) {
            // 664153 raises this image's count, not the imported image's.
            ++image->ref_count;
            image->BindImport(index, *importedImage, 0, ImageOwner());
            continue;
        }

        if (BufferCacheValue* importedBuffer = AttributeBufferCache::Find(importKey)) {
            ++importedBuffer->ref_count;
            image->BindImport(index, importedBuffer->data,
                               importedBuffer->size, BufferOwner());
        } else {
            image->BindImport(index, nullptr, 0, nullptr);
        }
    }
    image->Link();

    AttributeImageCache::Publish(key, image);
    return image;
}

}  // namespace nfs::attrib
