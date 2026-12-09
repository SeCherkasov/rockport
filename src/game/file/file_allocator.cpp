#include "game/file/file_allocator.h"
#include "game/file/filesystem/platform_settings.h"
#include "core/original.h"

namespace nfs::file {
namespace {
// This is the two-entry allocator ABI, not a C++ virtual class: its dispatch
// table has no destructor slot. The object owns all private allocator state.
struct AllocatorInterface;
struct AllocatorDispatch {
    void* (NFS_THISCALL *allocate)(AllocatorInterface*, unsigned, const FileAllocationNote*);
    void (NFS_THISCALL *release)(AllocatorInterface*, void*, unsigned);
};
struct AllocatorInterface { const AllocatorDispatch* dispatch; };
AllocatorInterface* Current() {
    return static_cast<AllocatorInterface*>(FileSettings().allocator);
}
}
void* FileAllocator::Allocate(unsigned bytes, const FileAllocationNote* notes) {
    auto* const allocator = Current();
    return allocator->dispatch->allocate(allocator, bytes, notes);
}
void FileAllocator::Release(void* block) {
    auto* const allocator = Current();
    allocator->dispatch->release(allocator, block, 0);
}
}  // namespace nfs::file
