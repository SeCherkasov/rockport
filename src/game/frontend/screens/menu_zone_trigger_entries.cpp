#include "game/frontend/screens/menuzonetrigger.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
// Capture the existing raw provider reply without changing its void C++ type.
// The aligned private call supplies the documented two-word {object, texture}
// packet and captures the accepted provider's full physical EAX reply.
// Caller-saved register/residual equivalence to each native call site remains
// unproved; this bridge does not establish it. These cells are not native homes.
extern "C" unsigned __attribute__((naked, noipa))
MenuZoneApplyTextureWord(void*, unsigned) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\tsubl $8, %esp\n\t"
        "movl 12(%ebp), %eax\n\tmovl 8(%ebp), %ecx\n\t"
        "pushl %eax\n\tpushl %ecx\n\t"
        "call " NFS_ASM_CODE(5331856) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}

extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
MenuZoneAcceptBody(MenuZoneTrigger* self, void* heldIcon, void* activity) {
    return self->AcceptActivitySelection(heldIcon, activity);
}
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
MenuZoneSafehouseBody(MenuZoneTrigger* self, void* heldIcon, int key) {
    return self->SelectSafehouseSelection(heldIcon, key);
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::AcceptActivity(void*, void*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx, -8\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -12\n\t"
        "movl %%ecx, %%esi\n\tleal -0x30(%%esi), %%ebx\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -16\n\t"
        "movl 0xc(%%esi), %%edi\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\t"
        "ret $4\n\t"
        :: [body] "i"(&MenuZoneAcceptBody) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::SelectSafehouse(void*, int) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx, -8\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -12\n\t"
        "movl 12(%%esp), %%ebp\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -16\n\t"
        "movl %%ecx, %%esi\n\tleal -0x30(%%esi), %%ebx\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -20\n\t"
        "movl 0xc(%%esi), %%edi\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebp\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\t"
        "ret $4\n\t"
        :: [body] "i"(&MenuZoneSafehouseBody) : "memory");
}

// Native clear has no saved homes; its final refresh remains a tail boundary.
unsigned NFS_THISCALL __attribute__((naked, noipa))
MenuZoneTrigger::ClearSelection(void*) {
    asm volatile("xorl %eax, %eax\n\tmovb %al, 0x1d(%ecx)\n\t"
                 "movl %eax, 0x14(%ecx)\n\tmovl %eax, 0x18(%ecx)\n\t"
                 "addl $-0x30, %ecx\n\tjmp " NFS_ASM_CODE(5673360) "\n\t");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057bd10, nfs::frontend::MenuZoneTrigger::AcceptActivity);
NFS_DIAGNOSTIC_CODE(0x0057bd10, nfs::frontend::MenuZoneTrigger::AcceptActivity);
NFS_BIND_CODE(0x0057bde0, nfs::frontend::MenuZoneTrigger::SelectSafehouse);
NFS_DIAGNOSTIC_CODE(0x0057bde0, nfs::frontend::MenuZoneTrigger::SelectSafehouse);
NFS_BIND_CODE(0x0057bea0, nfs::frontend::MenuZoneTrigger::ClearSelection);
NFS_DIAGNOSTIC_CODE(0x0057bea0, nfs::frontend::MenuZoneTrigger::ClearSelection);
