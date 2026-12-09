#include "game/nis/nisactivity.h"

#include "core/hook.h"

namespace nfs::nis {
namespace {
__attribute__((noipa, force_align_arg_pointer))
NISCarCell* volatile* IndexCarCell(NISCarTree* tree,
                                  volatile NISCarIndexArguments* arguments) {
    return tree->IndexIncoming(arguments);
}
__attribute__((noipa, force_align_arg_pointer))
volatile unsigned* InsertCarWithHint(NISCarTree* tree,
                                     volatile NISCarInsertArguments* arguments) {
    return tree->InsertWithHintIncoming(arguments);
}
}

__attribute__((naked)) void* NFS_THISCALL IndexCarCellEntry(void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&IndexCarCell));
    __builtin_unreachable();
}

__attribute__((naked)) void* NFS_THISCALL InsertCarWithHintEntry(
    void*, void*, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : "i"(&InsertCarWithHint));
    __builtin_unreachable();
}
}  // namespace nfs::nis

NFS_BIND_CODE(0x006fc270, nfs::nis::IndexCarCellEntry);
NFS_DIAGNOSTIC_CODE(0x006fc270, nfs::nis::IndexCarCellEntry);
NFS_BIND_CODE(0x006fbbf0, nfs::nis::InsertCarWithHintEntry);
NFS_DIAGNOSTIC_CODE(0x006fbbf0, nfs::nis::InsertCarWithHintEntry);
