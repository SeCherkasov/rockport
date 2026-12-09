#include "game/nis/nisactivity.h"

#include "core/hook.h"

namespace nfs::nis {
namespace {
__attribute__((noipa, force_align_arg_pointer))
volatile unsigned* RemoveCarRange(NISCarTree* tree,
                                  volatile NISCarRangeArguments* arguments) {
    return tree->RemoveRangeIncoming(arguments);
}
}

__attribute__((naked)) void* NFS_THISCALL RemoveCarRangeEntry(
    void*, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : "i"(&RemoveCarRange));
    __builtin_unreachable();
}
}  // namespace nfs::nis

NFS_BIND_CODE(0x006fb7f0, nfs::nis::RemoveCarRangeEntry);
NFS_DIAGNOSTIC_CODE(0x006fb7f0, nfs::nis::RemoveCarRangeEntry);
