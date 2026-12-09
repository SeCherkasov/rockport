#include "game/file/filesystem/platform_settings.h"
#include "game/file/whole_file.h"
#include "game/file/file_allocator.h"
#include "game/file/archives/archive_image.h"
#include "game/file/async/file_sync.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstdio>

namespace nfs::file {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const char bigFileHeaderFormat[20] __asm__("bigFileHeaderFormat");
#endif

namespace {
void AllocationNotes(FileAllocationNote* notes, unsigned line, const char* name, unsigned flags) {
    notes[0] = {6, line, notes + 1};
    notes[1] = {5, NFS_AT(rdata_008C21D0), notes + 2};
    notes[2] = {1, reinterpret_cast<unsigned>(name), notes + 3};
    notes[3] = {(flags >> 9) & 2u, FileSettings().allocationNoteValue, notes + 4};
    notes[4] = {(flags >> 6) & 4u, 1, nullptr};
}
unsigned RestPriority(int priority) { return static_cast<unsigned>(priority) - 1u; }
}
void* WholeFile::Load(int priority, WholeFileRequest& request) {
    auto* const handle = FileSync::Open(request.path, 1, static_cast<unsigned>(priority));
    if (handle == nullptr) return nullptr;
    const unsigned rest = RestPriority(priority);
    const unsigned bytes = static_cast<unsigned>(FileSync::Size(handle, rest));
    FileAllocationNote notes[5];
    AllocationNotes(notes, 0xab, request.path, request.flags);
    void* const block = FileAllocator::Allocate(bytes, notes);
    if (block == nullptr) {
        FileSync::Close(handle, rest);
        return nullptr;
    }
    FileSync::Read(handle, 0, block, static_cast<int>(bytes), rest);
    FileSync::Close(handle, rest);
    request.bytes = bytes;
    return block;
}
void* WholeFile::LoadArchiveDirectory(int priority, const ArchiveHeaderRequest& request) {
    alignas(128) unsigned char head[0x800];
    char name[0x104];
    auto* const handle = FileSync::Open(request.path, 1, static_cast<unsigned>(priority));
    const unsigned rest = RestPriority(priority);
    // This worker historically does not guard a failed open. Keep the same
    // request/completion path instead of inventing a different failure policy.
    FileSync::Read(handle, 0, head, sizeof(head), rest);
    void* result = nullptr;
    const ArchiveImage image(head);
    if (image.Format() != ArchiveImage::Kind::Unknown) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        std::snprintf(name, sizeof(name), bigFileHeaderFormat, request.path);
#else
        std::snprintf(name, sizeof(name), "BigFile Header (%s)", request.path);
#endif
        const int bytes = static_cast<int>(image.DirectoryBytes());
        FileAllocationNote notes[5];
        AllocationNotes(notes, 0x200, name, request.flags);
        void* const block = FileAllocator::Allocate(static_cast<unsigned>(bytes), notes);
        if (block == nullptr) {
            FileAllocator::Release(nullptr);
        } else {
            memory::PlatformBlockTransfers::Copy(
                block, head, static_cast<unsigned>(bytes > 0x800 ? 0x800 : bytes));
            if (bytes > 0x800) {
                FileSync::Read(handle, 0x800,
                    static_cast<unsigned char*>(block) + 0x800, bytes - 0x800, rest);
            }
            result = block;
        }
    }
    FileSync::Close(handle, rest);
    return result;
}
}  // namespace nfs::file
