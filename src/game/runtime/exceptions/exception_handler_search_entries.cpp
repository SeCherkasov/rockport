#include "game/runtime/exceptions/exception_handler_search.h"
#include "core/hook.h"

namespace nfs::runtime {
// Each boundary borrows original S+4..S+32; rethrow writes those same homes.
__attribute__((naked, noipa)) void ExceptionHandlerSearch::Search(
    void*, void*, void*, void*, void*, unsigned char, int, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SearchIncoming) : "memory");
}
__attribute__((naked, noipa)) void ExceptionHandlerSearch::SearchForeign(
    void*, void*, void*, void*, void*, int, int, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SearchForeignIncoming) : "memory");
}
}  // namespace nfs::runtime
NFS_DIAGNOSTIC_CODE(0x007cf7e0, nfs::runtime::ExceptionHandlerSearch::Search);
NFS_DIAGNOSTIC_CODE(0x007cfa80, nfs::runtime::ExceptionHandlerSearch::SearchForeign);
