#include "game/file/archives/resource_file.h"
#include "game/file/archives/chunk_loader.h"
#include "core/hook.h"

namespace nfs::memory {
void* HeapAlloc(unsigned bytes, unsigned flags);
void HeapFree(void* block);
}
namespace nfs::file {

struct __attribute__((may_alias)) ResourceSplitArguments {
    void** volatile block;
    unsigned* volatile size;
    volatile unsigned allocationFlags;
    void* volatile context;
};
static_assert(sizeof(ResourceSplitArguments) == 16);

namespace {
template<class T> volatile T& Cell(T* address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

struct LoadedChunkSplit {
    void* original;
    unsigned originalBytes;
    unsigned permanentBytes;

    bool HasTemporaryChunks() const {
        return ChunkRun::Partition(ChunkRetention::Temporary, original,
                                   originalBytes, nullptr) != 0;
    }
    void* CopyPermanentChunks(unsigned allocationFlags) const {
        void* const permanent = memory::HeapAlloc(permanentBytes, allocationFlags);
        ChunkRun::Partition(ChunkRetention::Permanent, original, originalBytes, permanent);
        return permanent;
    }
    void LoadAndReleaseOriginal(void* permanent, bool ownsOriginal) const {
        ChunkRun::ClearHeaders(original, originalBytes);
        ChunkRun::Load(original, originalBytes);
        ChunkRun::Load(permanent, permanentBytes);
        ChunkRun::Unload(original, originalBytes);
        if (ownsOriginal) memory::HeapFree(original);
    }
};
}  // namespace

bool ResourceFile::SplitAndLoadData() {
    ResourceSplitArguments arguments{&data, &size, allocation_flags,
                                    const_cast<char*>(allocation_name)};
    const bool split = SplitAndLoadBorrowed(arguments, owns_data != 0);
    if (split) owns_data = 1;
    return split;
}

bool ResourceFile::SplitAndLoadBorrowed(ResourceSplitArguments& arguments, bool ownsOriginal) {
    // Native holds the source and size through every loader/free callback.
    void** const block = arguments.block;
    unsigned* const size = arguments.size;
    void* const original = Cell(block);
    const unsigned bytes = Cell(size);
    if (original == nullptr || bytes == 0) return false;
    LoadedChunkSplit split{original, bytes,
        ChunkRun::Partition(ChunkRetention::Permanent, original, bytes, nullptr)};
    if (!split.HasTemporaryChunks()) {
        ChunkRun::Load(original, bytes);
        return false;
    }
    void* const permanent = split.CopyPermanentChunks(arguments.allocationFlags);
    split.LoadAndReleaseOriginal(permanent, ownsOriginal);
    // These output pointer cells are read again after HeapFree; they may alias
    // data changed by a handler. Size is published before ownership changes.
    unsigned* const finalSize = arguments.size;
    void** const finalBlock = arguments.block;
    Cell(finalSize) = split.permanentBytes;
    Cell(finalBlock) = permanent;
    return true;
}

struct ResourceFileChunkEntries {
    __attribute__((used, noinline)) static bool Split(ResourceSplitArguments* arguments) {
        return ResourceFile::SplitAndLoadBorrowed(*arguments, true);
    }
};

__attribute__((naked, noinline)) bool Split_658dd0(
        [[maybe_unused]] void** block, [[maybe_unused]] unsigned* size,
        [[maybe_unused]] unsigned flags, [[maybe_unused]] void* context) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&ResourceFileChunkEntries::Split));
}
}  // namespace nfs::file

NFS_BIND_CODE(0x00658dd0, nfs::file::Split_658dd0);
NFS_DIAGNOSTIC_CODE(0x00658dd0, nfs::file::Split_658dd0);
