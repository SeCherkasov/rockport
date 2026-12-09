#include "game/runtime/thread_errors.h"
#include "core/hook.h"

namespace nfs::runtime {
__attribute__((naked, noipa)) char* ThreadErrors::Text(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ThreadErrors::TextIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007cb140, nfs::runtime::ThreadErrors::Text);
NFS_DIAGNOSTIC_CODE(0x007cb140, nfs::runtime::ThreadErrors::Text);
