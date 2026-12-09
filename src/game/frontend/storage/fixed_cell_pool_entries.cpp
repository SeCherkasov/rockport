#include "game/frontend/storage/fixed_cell_pools.h"
#include "core/hook.h"

namespace nfs::frontend {

// The raw packet borrows the original item cell and captures incoming EAX.
// The helper reads the item only after the native nonempty-head gate; subsequent
// private calls cannot normalize original S+4 into a virtual-delete flag.
__attribute__((naked, noipa))
unsigned NFS_THISCALL FEFixedCellPool::ReleaseKeysRaw(FEFixedCellPool*, void*) {
    asm volatile("lea 4(%%esp),%%edx\n\t"
                 "push $8204\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
                 "ret $4" :: "i"(&ReleaseHeld) : "memory");
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL FEFixedCellPool::ReleaseTracksRaw(FEFixedCellPool*, void*) {
    asm volatile("lea 4(%%esp),%%edx\n\t"
                 "push $1676\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
                 "ret $4" :: "i"(&ReleaseHeld) : "memory");
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL FEFixedCellPool::ReleaseObjectsRaw(FEFixedCellPool*, void*) {
    asm volatile("lea 4(%%esp),%%edx\n\t"
                 "push $1548\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
                 "ret $4" :: "i"(&ReleaseHeld) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bd710, nfs::frontend::FEFixedCellBlock::Build);
NFS_DIAGNOSTIC_CODE(0x005bd710, nfs::frontend::FEFixedCellBlock::Build);
NFS_BIND_CODE(0x005b9410, nfs::frontend::FEFixedCellPool::ReleaseKeysRaw);
NFS_DIAGNOSTIC_CODE(0x005b9410, nfs::frontend::FEFixedCellPool::ReleaseKeysRaw);
NFS_BIND_CODE(0x005b9470, nfs::frontend::FEFixedCellPool::ReleaseTracksRaw);
NFS_DIAGNOSTIC_CODE(0x005b9470, nfs::frontend::FEFixedCellPool::ReleaseTracksRaw);
NFS_BIND_CODE(0x005b94d0, nfs::frontend::FEFixedCellPool::ReleaseObjectsRaw);
NFS_DIAGNOSTIC_CODE(0x005b94d0, nfs::frontend::FEFixedCellPool::ReleaseObjectsRaw);
