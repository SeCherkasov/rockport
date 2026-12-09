#include "game/frontend/widgets/festring.h"
#include "core/hook.h"

namespace nfs::frontend {
// 0x00515CC0 and 0x00515D70 are cdecl with bare RET. Borrowing the actual
// cells also keeps variadic argument addresses in their original caller packet.
unsigned FEString::PublishWide(void*, const void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t" : : "i"(&FEString::PublishWideFromCells));
}

int FEString::Format(void*, const void*, ...) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t" : : "i"(&FEString::FormatFromCells));
}

// 0x00515D20: no incoming stack words; copy the three register arguments.
int FEString::FormatFromRegisters() {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t" : : "i"(&FEString::FormatArguments));
}

// 0x00515DB0: external text-source receiver in ECX, one string cell, RET4.
// The source's observed +4 pointer is not a complete embedded FEString object.
bool FEString::PublishTerminated(void*, void*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 8(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4\n\t" : : "i"(&FEString::PublishTerminatedFromCells));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515cc0, nfs::frontend::FEString::PublishWide);
NFS_DIAGNOSTIC_CODE(0x00515cc0, nfs::frontend::FEString::PublishWide);
NFS_BIND_CODE(0x00515d70, nfs::frontend::FEString::Format);
NFS_DIAGNOSTIC_CODE(0x00515d70, nfs::frontend::FEString::Format);
NFS_BIND_CODE(0x00515db0, nfs::frontend::FEString::PublishTerminated);
NFS_DIAGNOSTIC_CODE(0x00515db0, nfs::frontend::FEString::PublishTerminated);

NFS_BIND_CODE(0x00515d20, nfs::frontend::FEString::FormatFromRegisters);
NFS_DIAGNOSTIC_CODE(0x00515d20, nfs::frontend::FEString::FormatFromRegisters);
