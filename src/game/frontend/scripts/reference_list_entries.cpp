#include "game/frontend/scripts/fereflist.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
FERefList* DeleteIncoming(FERefList* list, volatile unsigned* flags) {
    return list->DeleteBorrowed(*flags);
}
}  // namespace

// Clear may modify the caller's actual flag word before the deleting test.
__attribute__((naked, noipa))
FERefList* NFS_THISCALL FERefList::Delete(FERefList*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" :: "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ad400, nfs::frontend::FERefList::Initialize);
NFS_DIAGNOSTIC_CODE(0x005ad400, nfs::frontend::FERefList::Initialize);
NFS_BIND_CODE(0x005ad440, nfs::frontend::FERefList::ResolveHead);
NFS_DIAGNOSTIC_CODE(0x005ad440, nfs::frontend::FERefList::ResolveHead);
NFS_BIND_CODE(0x005b8f90, nfs::frontend::FERefList::SetBorrowed);
NFS_DIAGNOSTIC_CODE(0x005b8f90, nfs::frontend::FERefList::SetBorrowed);
NFS_BIND_CODE(0x005b95a0, nfs::frontend::FERefList::Reset);
NFS_DIAGNOSTIC_CODE(0x005b95a0, nfs::frontend::FERefList::Reset);
NFS_BIND_CODE(0x005b95c0, nfs::frontend::FERefList::Delete);
NFS_DIAGNOSTIC_CODE(0x005b95c0, nfs::frontend::FERefList::Delete);
