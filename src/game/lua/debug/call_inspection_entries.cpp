#include "game/lua/debug/call_inspection.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {

int __attribute__((naked, noipa)) Descend_6063c0(void*, int, void*) {
    asm volatile("jmp %P0" :: "i"(&CallInspection::FindFrame) : "memory");
}

// EDX is untouched by the native active-prototype lookup.
void* __attribute__((naked, noipa)) NFS_REGPARM3 Get_606440(void*) {
    asm volatile("pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2,-8\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 :: "i"(&CallInspection::ActivePrototype) : "memory");
}

int __attribute__((naked, noipa)) NFS_REGPARM3 Test_606460(void*) {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CallInspection::HasValidReturn) : "memory");
}

// The native bytecode walk uses the original EDX after this call.
int __attribute__((naked, noipa)) NFS_REGPARM3 Test_606490(void*, int) {
    asm volatile("pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2,-8\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 :: "i"(&CallInspection::HasOpenResult) : "memory");
}

// ECX holds the prototype throughout the native operand predicate.
int __attribute__((naked, noipa)) NFS_REGPARM3 Test_6064c0(int, int, void*) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1,-8\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret"
                 :: "i"(&CallInspection::IsOperandValid) : "memory");
}

unsigned __attribute__((naked, noipa)) Name_6068b0(void*) {
    asm volatile("jmp %P0" :: "i"(&CallInspection::LastInstruction) : "memory");
}

const char* __attribute__((naked, noipa)) NFS_REGPARM3 Name_6068d0(int, int, void*) {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&CallInspection::ConstantText) : "memory");
}

// The searched pointer in EDX survives the native range scan.
int __attribute__((naked, noipa)) NFS_REGPARM3 Contains_606900(int, void*, void*) {
    asm volatile("pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2,-8\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 :: "i"(&CallInspection::ContainsSlot) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x006063c0, nfs::lua::Descend_6063c0);
NFS_DIAGNOSTIC_CODE(0x006063c0, nfs::lua::Descend_6063c0);
NFS_BIND_CODE(0x00606440, nfs::lua::Get_606440);
NFS_DIAGNOSTIC_CODE(0x00606440, nfs::lua::Get_606440);
NFS_BIND_CODE(0x00606460, nfs::lua::Test_606460);
NFS_DIAGNOSTIC_CODE(0x00606460, nfs::lua::Test_606460);
NFS_BIND_CODE(0x00606490, nfs::lua::Test_606490);
NFS_DIAGNOSTIC_CODE(0x00606490, nfs::lua::Test_606490);
NFS_BIND_CODE(0x006064c0, nfs::lua::Test_6064c0);
NFS_DIAGNOSTIC_CODE(0x006064c0, nfs::lua::Test_6064c0);
NFS_BIND_CODE(0x006068b0, nfs::lua::Name_6068b0);
NFS_DIAGNOSTIC_CODE(0x006068b0, nfs::lua::Name_6068b0);
NFS_BIND_CODE(0x006068d0, nfs::lua::Name_6068d0);
NFS_DIAGNOSTIC_CODE(0x006068d0, nfs::lua::Name_6068d0);
NFS_BIND_CODE(0x00606900, nfs::lua::Contains_606900);
NFS_DIAGNOSTIC_CODE(0x00606900, nfs::lua::Contains_606900);
