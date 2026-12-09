#include "game/frontend/storage/fixed_cell_pools.h"
#include "core/hook.h"

namespace nfs::frontend {

// Borrow the original flags BYTE rather than normalizing its word in a child
// packet. Destruction may change that cell before the deleting branch reads it.
__attribute__((naked, noipa))
FEObjectCell* NFS_THISCALL FEObjectCell::Delete(FEObjectCell*, unsigned) {
    asm volatile("lea 4(%%esp),%%edx\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" :: "i"(&DeleteHeld) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ad740, nfs::frontend::FEObjectCell::Initialize);
NFS_DIAGNOSTIC_CODE(0x005ad740, nfs::frontend::FEObjectCell::Initialize);
NFS_BIND_CODE(0x005be440, nfs::frontend::FEObjectCell::Destroy);
NFS_DIAGNOSTIC_CODE(0x005be440, nfs::frontend::FEObjectCell::Destroy);
NFS_BIND_CODE(0x005c06e0, nfs::frontend::FEObjectCell::Delete);
NFS_DIAGNOSTIC_CODE(0x005c06e0, nfs::frontend::FEObjectCell::Delete);
