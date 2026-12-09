#include "game/attrib/database/current_database.h"
#include "game/attrib/original_data/owned_record_names.h"
#include "game/attrib/images/frontend_attributes.h"

#include "core/hash.h"
#include "core/original.h"
#include "game/attrib/database/database.h"
#include "game/attrib/images/attribute_pack.h"
#include "game/attrib/images/chunk_image.h"
#include "game/attrib/images/image_cache.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::attrib {
namespace {
// Bind the old data boundary once; the generated globals need not be adjacent.
ChunkImage*& GlobalImage() {
    return *reinterpret_cast<ChunkImage**>(NFS_AT_INT(bss_009258A4));
}
ChunkImage*& FrontendImage() {
    return *reinterpret_cast<ChunkImage**>(NFS_AT_INT(bss_009258A8));
}
void*& FrontendData() {
    return *reinterpret_cast<void**>(NFS_AT_INT(bss_009258AC));
}
bool& UsesTemporaryAllocator() {
    return *reinterpret_cast<bool*>(NFS_AT_INT(bss_009258B0));
}
const auto* const kScratchVtable = reinterpret_cast<const memory::AllocatorVtable*>(
    NFS_AT_INT(frontEndAttributeChunkBaseTable));
}  // namespace

void FrontendAttributes::Load(bool temporaryAllocator) {
    if (FrontendImage() != nullptr) return;
    const unsigned readFlags = 0x1000u |
        (temporaryAllocator ? 0u : memory::kHeapFromBottom);
    const unsigned dataFlags = temporaryAllocator ? memory::kHeapFromBottom : 0u;
    int unusedSize = 0;
    void* const fileBuffer = file::ReadWhole(reinterpret_cast<const char*>(NFS_AT(rdata_008A8FCC)),
                                       &unusedSize, readFlags);
    UsesTemporaryAllocator() = temporaryAllocator;
    memory::Allocator scratch;
    scratch.vtable = kScratchVtable;
    memory::Allocator* saved = nullptr;
    if (temporaryAllocator) saved = memory::SetCurrentAllocator(&scratch);
    FrontendImage() = static_cast<AttributePack*>(fileBuffer)->LoadEntry(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A8FC0)), &FrontendData(), dataFlags);
    // 664500 has no unwind frame; restoration belongs only to the normal path.
    if (saved != nullptr) memory::SetCurrentAllocator(saved);
    memory::HeapFree(fileBuffer);
}

void FrontendAttributes::Unload() {
    memory::Allocator scratch;
    scratch.vtable = kScratchVtable;
    memory::Allocator* saved = nullptr;
    if (UsesTemporaryAllocator()) saved = memory::SetCurrentAllocator(&scratch);
    GlobalImage()->NotifyUnload();
    FrontendImage()->Unload();
    CurrentDatabase()->Flush();
    FrontendImage()->ReleaseReference();
    FrontendImage() = nullptr;
    AttributeBufferCache::Unregister(HashString(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A9004))));
    AttributeImageCache::Unregister(reinterpret_cast<const char*>(NFS_AT(rdata_008A8FF4)));
    memory::HeapFree(FrontendData());
    FrontendData() = nullptr;
    if (saved != nullptr) memory::SetCurrentAllocator(saved);
    UsesTemporaryAllocator() = false;
}
}  // namespace nfs::attrib
