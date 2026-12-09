#include "game/file/async/memory_file.h"
#include "game/file/async/queued_file_service.h"
#include "game/file/bfile_system.h"
#include "game/memory/heap/general_heap.h"

namespace nfs::file {
static_assert(sizeof(decltype(&MemoryFile::Complete)) == sizeof(unsigned));
void* MemoryFile::Load(const char* name) {
    // Native keeps the original name across both size and allocation callbacks.
    const char* const volatile heldName = name;
    const unsigned bytes = static_cast<unsigned>(GetSize(heldName));
    void* const block = memory::GeneralHeap::Allocate(bytes, 0x1040u);
    QueuedFileService::Queue(block, heldName, 0u, bytes,
        reinterpret_cast<unsigned>(&MemoryFile::Complete), block, nullptr);
    // Completion publishes this same allocation; no new failure/unwind release.
    return block;
}
} // namespace nfs::file
