#include "game/frontend/storage/multi_pool.h"
#include "core/hook.h"

namespace nfs::frontend {

// Copy the held native word into a private packet before any callback. The
// original caller's word must survive allocator spills and virtual-delete tails.
__attribute__((naked, noipa))
void* NFS_THISCALL FEMultiPool::Allocate(FEMultiPool*, unsigned) {
    asm volatile("push 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret $4" :: "i"(&AllocateHeld) : "memory");
}

__attribute__((naked, noipa))
void NFS_THISCALL FEMultiPool::Release(FEMultiPool*, void*) {
    asm volatile("push 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret $4" :: "i"(&ReleaseHeld) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bcb70, nfs::frontend::FEMultiPool::Allocate);
NFS_DIAGNOSTIC_CODE(0x005bcb70, nfs::frontend::FEMultiPool::Allocate);
NFS_BIND_CODE(0x005b2b60, nfs::frontend::FEMultiPool::Release);
NFS_DIAGNOSTIC_CODE(0x005b2b60, nfs::frontend::FEMultiPool::Release);
