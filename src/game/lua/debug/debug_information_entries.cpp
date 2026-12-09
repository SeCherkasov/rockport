#include "game/lua/debug/debug_information.h"
#include "core/hook.h"

namespace nfs::lua {
void __attribute__((naked, noipa)) FunctionInformationEntry() {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&DebugInformation::DescribeFunction) : "memory");
}
void __attribute__((naked, noipa)) TailInformationEntry(ValueStack*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&DebugInformation::DescribeTailCall) : "memory");
}
int __attribute__((naked, noipa)) OptionsInformationEntry(ValueStack*, const char*) {
    asm volatile("lea 4(%%esp),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        :: "i"(&DebugInformation::FillOptions) : "memory");
}

int DebugInformation::Query(ValueStack*, const char*, DebugInformationRecord*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&QueryIncoming) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060b340, nfs::lua::FunctionInformationEntry);
NFS_DIAGNOSTIC_CODE(0x0060b340, nfs::lua::FunctionInformationEntry);
NFS_BIND_CODE(0x0060b430, nfs::lua::TailInformationEntry);
NFS_DIAGNOSTIC_CODE(0x0060b430, nfs::lua::TailInformationEntry);
NFS_BIND_CODE(0x0060e480, nfs::lua::OptionsInformationEntry);
NFS_DIAGNOSTIC_CODE(0x0060e480, nfs::lua::OptionsInformationEntry);
NFS_BIND_CODE(0x00614f40, nfs::lua::DebugInformation::Query);
NFS_DIAGNOSTIC_CODE(0x00614f40, nfs::lua::DebugInformation::Query);
