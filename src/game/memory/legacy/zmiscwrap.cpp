#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"

namespace nfs::memory {

// 0x00652AE0, plain `ret` -- cdecl, one stack word.
void* Allocate_652ae0(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// 0x00652AF0 -- the same body again. MSVC left the two copies standing; so do
// we, because two addresses need two replacements.
void* Allocate_652af0(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// Cdecl front for the pool's thiscall allocation entry.
void* FastAllocate_653920(unsigned size, const char* tag) {
    return FastMemAlloc(kFastMem, size, tag);
}

// The original refuses a null block before calling the pool.
void FastRelease_653940(void* block, unsigned size, const char* tag) {
    if (block == nullptr) {
        return;
    }
    FastMemFree(kFastMem, block, size, tag);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00652ae0, nfs::memory::Allocate_652ae0);
NFS_DIAGNOSTIC_CODE(0x00652ae0, nfs::memory::Allocate_652ae0);
NFS_BIND_CODE(0x00652af0, nfs::memory::Allocate_652af0);
NFS_DIAGNOSTIC_CODE(0x00652af0, nfs::memory::Allocate_652af0);
NFS_BIND_CODE(0x00653920, nfs::memory::FastAllocate_653920);
NFS_DIAGNOSTIC_CODE(0x00653920, nfs::memory::FastAllocate_653920);
NFS_BIND_CODE(0x00653940, nfs::memory::FastRelease_653940);
NFS_DIAGNOSTIC_CODE(0x00653940, nfs::memory::FastRelease_653940);
