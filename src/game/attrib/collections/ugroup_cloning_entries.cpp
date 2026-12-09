#include "game/attrib/collections/ugroup.h"
#include "core/hook.h"

namespace nfs::attrib {
extern "C" __attribute__((noipa, force_align_arg_pointer))
UGroup* UGroupAppendCloneIncoming(UGroup* group, volatile unsigned* sourceResultWord) {
    return group->AppendCloneBorrowed(*sourceResultWord);
}
extern "C" __attribute__((noipa, force_align_arg_pointer))
UGroup* UGroupCloneDetachedIncoming(const volatile unsigned* sourceWord) {
    return UGroup::CloneDetachedBorrowed(*sourceWord);
}

__attribute__((naked, noipa)) UGroup* AppendGroupCloneFront() {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&UGroupAppendCloneIncoming) : "memory");
}
__attribute__((naked, noipa)) UGroup* CloneDetachedGroupFront() {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&UGroupCloneDetachedIncoming) : "memory");
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005d2240, nfs::attrib::AppendGroupCloneFront);
NFS_DIAGNOSTIC_CODE(0x005d2240, nfs::attrib::AppendGroupCloneFront);
NFS_BIND_CODE(0x005d2500, nfs::attrib::CloneDetachedGroupFront);
NFS_DIAGNOSTIC_CODE(0x005d2500, nfs::attrib::CloneDetachedGroupFront);
