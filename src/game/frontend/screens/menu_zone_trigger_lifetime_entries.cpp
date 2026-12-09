#include "game/frontend/screens/menuzonetrigger.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"

namespace nfs::frontend {
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
MenuZoneDestroyBody(MenuZoneTrigger* self, volatile unsigned* stage,
    volatile unsigned* savedSelf) {
    return self->DestroyBorrowed(stage, savedSelf);
}
extern "C" void __attribute__((noipa, force_align_arg_pointer))
MenuZoneReleaseStorage(void* storage) {
    memory::runtime::Release(storage);
}
// Named data homes are borrowed; original handler/previous-FS metadata cells
// S-8/S-C are private reserved slots under portable runtime cleanup. Private
// helper cells, fault identity and caller-saved bookkeeping are not identical.
unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::Destroy(MenuZoneTrigger*) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -24\n\t"
        "movl %%ecx, %%esi\n\tmovl %%esi, 4(%%esp)\n\t"
        "leal 4(%%esp), %%eax\n\tleal 16(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "addl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\tret\n\t"
        :: [body] "i"(&MenuZoneDestroyBody) : "memory");
}
MenuZoneTrigger* NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::Delete(MenuZoneTrigger*, unsigned) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl %%ecx, %%esi\n\tcall %P[destroy]\n\t"
        "testb $1, 8(%%esp)\n\tje 1f\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[release]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1:\n\tmovl %%esi, %%eax\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4\n\t"
        :: [destroy] "i"(&MenuZoneTrigger::Destroy), [release] "i"(&MenuZoneReleaseStorage)
        : "memory");
}
MenuZoneTrigger* NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::DeleteSecondary(void*, unsigned) {
    asm volatile("subl $0x30, %%ecx\n\tjmp %P[entry]\n\t"
        :: [entry] "i"(&MenuZoneTrigger::Delete) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x005a0680, nfs::frontend::MenuZoneTrigger::Destroy);
NFS_DIAGNOSTIC_CODE(0x005a0680, nfs::frontend::MenuZoneTrigger::Destroy);
NFS_BIND_CODE(0x005a0660, nfs::frontend::MenuZoneTrigger::Delete);
NFS_DIAGNOSTIC_CODE(0x005a0660, nfs::frontend::MenuZoneTrigger::Delete);
NFS_BIND_CODE(0x005a0650, nfs::frontend::MenuZoneTrigger::DeleteSecondary);
NFS_DIAGNOSTIC_CODE(0x005a0650, nfs::frontend::MenuZoneTrigger::DeleteSecondary);
