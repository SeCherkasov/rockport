#include "game/file/archives/resource_file.h"
#include "game/file/file_storage.h"
#include "game/file/archives/block_decompression.h"
#include "game/file/archives/archive_decode_cohort.h"
#include "game/file/archives/packed_block.h"
#include "game/file/archives/chunk_loader.h"
#include "game/file/async/queued_file_service.h"
#include "game/file/bfile_system.h"
#include "game/string/shared_string_pool.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void HeapFree(void* block);
void* HeapAlloc(unsigned size, unsigned flags);
unsigned HeapLargestFreeBlock(unsigned flags);
}
namespace nfs::file {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}

ResourceFile* ResourceFile::Construct(void* storage, const char* path,
                                     unsigned type, unsigned options,
                                     unsigned offset, unsigned override_size) {
    auto* file = static_cast<ResourceFile*>(storage);
    ArchiveDecodeCohort::CancelOwner(file);
    file->kind = type;
    file->owns_data = 1;
    file->flags = options;
    file->file_offset = offset;
    file->size_override = override_size;
    file->name = str::SharedStringPool::Current().Allocate(path);
    file->unknown_20 = nullptr;
    file->pending_reads = 0;
    file->loaded = 0;
    file->unknown_4c = 0;
    file->unknown_44 = 0;
    file->unknown_48 = 0;
    file->completion = nullptr;
    file->completion_context = 0;
    file->allocation_flags = 0x2000u;
    file->allocation_name = str::SharedStringPool::Current().Allocate(path);
    file->unknown_20 = nullptr;
    int bytes = GetSize(file->name);
    if (bytes < 0) bytes = 0;
    file->size = static_cast<unsigned>(bytes);
    file->data = nullptr;
    if (bytes != 0 && file->size_override != 0) {
        file->size = file->size_override;
    }
    return file;
}

void ResourceFile::Destroy() {
    ArchiveDecodeCohort::CancelOwner(this);
    if (data != nullptr) {
        ChunkRun::Unload(data, size);
        // Handlers can replace the data pointer or transfer ownership.
        if (owns_data != 0 && data != nullptr) {
            memory::HeapFree(data);
            data = nullptr;
        }
    }
    str::SharedStringPool::Current().Release(name);
    str::SharedStringPool::Current().Release(unknown_20);
    str::SharedStringPool::Current().Release(allocation_name);
}

void ResourceFile::SetName(const char* path) {
    str::SharedStringPool::Current().Release(name);
    name = str::SharedStringPool::Current().Allocate(path);
}

void ResourceFile::SetAllocation(unsigned options, const char* label) {
    allocation_flags = options;
    // This entry assigns another shared string without releasing the old one.
    allocation_name = str::SharedStringPool::Current().Allocate(label);
}

namespace {
void AllocateResourceMemory(ResourceFile& file, unsigned char forced) {
    int bytes = static_cast<int>(file.size);
    if (bytes == 0) return;
    unsigned options = file.allocation_flags;
    if ((file.flags & 2u) != 0) options |= 0x40u;
    const unsigned pool = options & 0xfu;
    if (forced != 0) {
        options |= 0x40u;
        if (pool != 0) options &= 0xfffffff0u;
    } else if (pool != 0) {
        bytes = static_cast<int>(file.size);
        if (bytes > static_cast<int>(memory::HeapLargestFreeBlock(options))) {
            options &= 0xfffffff0u;
        }
    }
    file.data = memory::HeapAlloc(static_cast<unsigned>(bytes), options);
}
}
void ResourceFile::AllocateMemory(unsigned char forced) {
    ArchiveDecodeCohort::CancelOwner(this);
    AllocateResourceMemory(*this, forced);
}

void ResourceFile::FreeMemory() {
    ArchiveDecodeCohort::CancelOwner(this);
    if (owns_data == 0 || data == nullptr) return;
    memory::HeapFree(data);
    data = nullptr;
}

void ResourceFile::LoadData(void* chunks) {
    ArchiveDecodeCohort::CancelOwner(this);
    data = chunks;
    ChunkRun::Load(chunks, size);
}
void ResourceFile::UnloadData() {
    ArchiveDecodeCohort::CancelOwner(this);
    ChunkRun::Unload(data, size);
    data = nullptr;
}

ResourceFile* ResourceFile::CompleteRead(ResourceFile* resource) {
    --resource->pending_reads;
    return resource;
}

unsigned ResourceFile::BeginLoad(Completion* callback, unsigned context) {
    ArchiveDecodeCohort::CancelOwner(this);
    completion = callback;
    completion_context = context;
    ++PendingResourceCount();
    if (data == nullptr) {
        AllocateMemory(static_cast<unsigned char>((flags >> 3) & 0xffffff01u));
    }
    const unsigned bytes = size;
    if (bytes == 0) return 0;
    const char* const path = name;
    ++pending_reads;
    return QueuedFileService::QueueCompatibility(data, path, file_offset, bytes,
        reinterpret_cast<unsigned>(&ResourceFile::CompleteRead), this, nullptr);
}

void ResourceFile::FinishLoading() {
    if (loaded != 0 || pending_reads != 0) return;
    if ((flags & 8u) != 0) {
        void* const packed = data;
        if (packed != nullptr && PackedBlock::IsRecognized(packed) != 0) {
            const unsigned packedBytes = size;
            const unsigned bytes = static_cast<unsigned*>(packed)[2];
            size = bytes;
            data = nullptr;
            if (bytes != 0) {
                AllocateResourceMemory(*this, 0);
                unsigned decoded = 0;
                if (!ArchiveDecodeCohort::Consume(this, packed, packedBytes, data, bytes, decoded))
                    BlockDecompressor::Decode(packed, data);
            }
            ArchiveDecodeCohort::CancelOwner(this);
            memory::HeapFree(packed);
        }
    }
    ArchiveDecodeCohort::CancelOwner(this);
    SplitAndLoadData();
    if ((flags & 4u) != 0) {
        if (data != nullptr) FreeMemory();
        size = 0;
    }
    loaded = 1;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0064acb0, nfs::file::ResourceFile::CompleteRead);
NFS_DIAGNOSTIC_CODE(0x0064acb0, nfs::file::ResourceFile::CompleteRead);
