#include "game/file/bfile_text_output.h"
#include "core/hook.h"

namespace nfs::file {
namespace {
int __attribute__((noipa, force_align_arg_pointer)) PrintBody(volatile unsigned* incoming) {
    return BFileTextOutput::PrintArguments(incoming);
}
}

int __attribute__((naked, noipa)) BFileTextOutput::Print(BFile*, const char*, ...) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PrintBody) : "eax", "memory");
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0065af10, nfs::file::BFileTextOutput::Print);
NFS_DIAGNOSTIC_CODE(0x0065af10, nfs::file::BFileTextOutput::Print);
NFS_BIND_CODE(0x0065d570, nfs::file::BFileTextOutput::PrintListing);
NFS_DIAGNOSTIC_CODE(0x0065d570, nfs::file::BFileTextOutput::PrintListing);
