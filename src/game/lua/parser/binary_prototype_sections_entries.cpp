#include "game/lua/parser/binary_prototype_sections.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::lua {
void BinaryPrototypeSections::ReadInstructions(BinaryChunkLoadState*, FunctionPrototype*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&ReadInstructionArguments) : "memory");
}
void BinaryPrototypeSections::ReadLineNumbers(BinaryChunkLoadState*, FunctionPrototype*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&ReadLineArguments) : "memory");
}
void BinaryPrototypeSections::ReadConstants(BinaryChunkLoadState*, FunctionPrototype*) {
    asm volatile("mov 4(%%esp),%%eax\n\tlea 8(%%esp),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&ReadConstantsIncoming) : "memory");
}
void __attribute__((naked, noipa)) LoadConstants_614830(void*) {
    asm volatile("lea 4(%%esp),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&BinaryPrototypeSections::ReadConstantsIncoming) : "memory");
}
void LoadLocalsBody(void* load, void* prototype) {
    BinaryPrototypeSections::ReadLocals(static_cast<BinaryChunkLoadState*>(load),
                                      static_cast<FunctionPrototype*>(prototype));
}
NFS_TAKES_EAX_EDI_CDECL void __attribute__((naked)) LoadLocals_614620() {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0,%%eax\n\tcall *%%eax\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret" :: "i"(&LoadLocalsBody) : "memory");
    __builtin_unreachable();
}
void __attribute__((naked, noipa)) LoadLines_614590(void*, void*) {
    asm volatile("jmp %P0" :: "i"(&BinaryPrototypeSections::ReadInstructions) : "memory");
}
void __attribute__((naked, noipa)) LoadCode_6146e0(void*, void*) {
    asm volatile("jmp %P0" :: "i"(&BinaryPrototypeSections::ReadLineNumbers) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x00614590, nfs::lua::LoadLines_614590);
NFS_DIAGNOSTIC_CODE(0x00614590, nfs::lua::LoadLines_614590);
NFS_BIND_CODE(0x00614620, nfs::lua::LoadLocals_614620);
NFS_DIAGNOSTIC_CODE(0x00614620, nfs::lua::LoadLocals_614620);
NFS_BIND_CODE(0x006146e0, nfs::lua::LoadCode_6146e0);
NFS_DIAGNOSTIC_CODE(0x006146e0, nfs::lua::LoadCode_6146e0);
NFS_BIND_CODE(0x00614830, nfs::lua::LoadConstants_614830);
NFS_DIAGNOSTIC_CODE(0x00614830, nfs::lua::LoadConstants_614830);
