#include "game/frontend/screens/menuzonetrigger.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
// Private aligned packets capture the unchanged accepted providers' physical
// EAX. Native residual equivalence/caller-saved residue is not newly proved.
// These frames are not named native homes.
extern "C" unsigned __attribute__((naked, noipa))
MenuZoneRefreshWord(void*, unsigned) {
    asm volatile("pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\t"
        "movl 12(%ebp), %eax\n\tmovl 8(%ebp), %ecx\n\t"
        "call " NFS_ASM_CODE(5673360) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}
extern "C" unsigned __attribute__((naked, noipa))
MenuZoneRunningWord(void*, unsigned, unsigned) {
    asm volatile("pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\t"
        "subl $8, %esp\n\tmovl 16(%ebp), %eax\n\t"
        "pushl 12(%ebp)\n\tpushl 8(%ebp)\n\t"
        "call " NFS_ASM_CODE(5328288) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}
extern "C" unsigned __attribute__((naked, noipa))
MenuZoneStartWord(void*, unsigned) {
    asm volatile("pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\t"
        "subl $4, %esp\n\tmovl 12(%ebp), %eax\n\t"
        "pushl $1\n\tpushl $0x5079c8f8\n\tpushl 8(%ebp)\n\t"
        "call " NFS_ASM_CODE(5328144) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}

extern "C" unsigned long long __attribute__((noipa, force_align_arg_pointer))
MenuZoneUpdateBody(MenuZoneTrigger* self, unsigned value, volatile int* elapsed) {
    const auto result = self->AdvancePresentation(value, elapsed);
    return result.value | (static_cast<unsigned long long>(result.playNotice) << 32);
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::Update(MenuZoneTrigger*, void*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -12\n\t"
        "movl %%ecx, %%esi\n\tmovb 0x4c(%%esi), %%al\n\ttestb %%al, %%al\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -16\n\t"
        "leal 8(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "testl %%edx, %%edx\n\t.cfi_remember_state\n\tjne 1f\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $4\n\t"
        "1:\n\t.cfi_restore_state\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl $0x13, 4(%%esp)\n\t"
        "movl " NFS_ASM_AT(bss_00911FA8, +0x0, 0x00911fa8) ", %%ecx\n\t"
        "jmp " NFS_ASM_CODE(4909296) "\n\t"
        :: [body] "i"(&MenuZoneUpdateBody) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057bbc0, nfs::frontend::MenuZoneTrigger::Update);
NFS_DIAGNOSTIC_CODE(0x0057bbc0, nfs::frontend::MenuZoneTrigger::Update);
