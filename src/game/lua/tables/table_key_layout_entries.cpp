#include "game/lua/tables/table_key_layout.h"
#include "core/hook.h"

namespace nfs::lua {
// Native arrayindex borrows the key in ESI, consumes no stack words and
// preserves ECX around conversion; its complete signed reply is in EAX.
int __attribute__((naked, noipa)) ArrayIndex_6078e0() {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&TableKeyLayout::ArrayIndex) : "memory");
}
// Native hashnum receives the table in ESI and one original number word.
__attribute__((naked, noipa)) void* NodeForNumber_6077d0() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&TableKeyLayout::NumberNode));
}
__attribute__((naked, noipa)) void* Slot_607810(void*, void*) {
    asm volatile("jmp %P0" :: "i"(&TableKeyLayout::MainNode));
}
// The histogram is in EDX; total and both output pointers stay borrowed.
__attribute__((naked, noipa)) int Sizes_607920() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&TableKeyLayout::ChooseArrayArguments));
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x006078e0, nfs::lua::ArrayIndex_6078e0);
NFS_DIAGNOSTIC_CODE(0x006078e0, nfs::lua::ArrayIndex_6078e0);

NFS_BIND_CODE(0x006077d0, nfs::lua::NodeForNumber_6077d0);
NFS_DIAGNOSTIC_CODE(0x006077d0, nfs::lua::NodeForNumber_6077d0);
NFS_BIND_CODE(0x00607810, nfs::lua::Slot_607810);
NFS_DIAGNOSTIC_CODE(0x00607810, nfs::lua::Slot_607810);
NFS_BIND_CODE(0x00607920, nfs::lua::Sizes_607920);
NFS_DIAGNOSTIC_CODE(0x00607920, nfs::lua::Sizes_607920);
