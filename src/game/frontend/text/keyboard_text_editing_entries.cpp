#include "game/frontend/text/keyboard_text_editing.h"
#include "core/hook.h"

namespace nfs::frontend {
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
KeyboardInsertBody(FEKeyboard* self, unsigned heldByte, volatile KeyboardEditArgument* argument) {
    return self->InsertCharacterBorrowed(static_cast<unsigned char>(heldByte), *argument);
}
extern "C" void __attribute__((noipa, force_align_arg_pointer))
KeyboardEraseBody(FEKeyboard* self, unsigned heldSelection, volatile KeyboardEditArgument* argument) {
    self->EraseCharacterBorrowed(static_cast<unsigned char>(heldSelection), *argument);
}

// Full physical EAX of the accepted keypad update. Its original undocumented
// residue equivalence/private provider homes are not newly asserted.
extern "C" unsigned NFS_THISCALL __attribute__((naked, noipa))
KeyboardEditKeypadReply(FEKeyboard*) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\tandl $-16, %esp\n\t"
        "call " NFS_ASM_CODE(5857152) "\n\tleave\n\t.cfi_def_cfa %esp, 4\n\t"
        ".cfi_restore %ebp\n\tret\n\t");
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
FEKeyboard::AppendChar(FEKeyboard*, unsigned char) {
    asm volatile(
        // Native stores saved EBX before loading the original S4 byte into BL.
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx, -8\n\t"
        "movb 8(%%esp), %%bl\n\ttestb %%bl, %%bl\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -12\n\t"
        "movl %%ecx, %%esi\n\tjz 1f\n\t"
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%esp, %%edx\n\t"
        "movzbl %%bl, %%eax\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        // Zero byte takes no helper path and leaves incoming full EAX intact.
        "1: popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\tret $4\n\t"
        :: [body] "i"(&KeyboardInsertBody) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
FEKeyboard::Backspace(FEKeyboard*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl %%ecx, %%esi\n\tmovb 56(%%esi), %%al\n\ttestb %%al, %%al\n\t"
        // Selection was already read if its field aliases the next saved home.
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -12\n\t"
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%esp, %%edx\n\t"
        "movzbl %%al, %%eax\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "movl %%esi, %%ecx\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        // True native tail: FE243 sees this entry's original S, not a helper S.
        "jmp %P[refresh]\n\t"
        :: [body] "i"(&KeyboardEraseBody),
           [refresh] "i"(&FEKeyboard::PublishFittedText) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a18f0, nfs::frontend::FEKeyboard::AppendChar);
NFS_DIAGNOSTIC_CODE(0x005a18f0, nfs::frontend::FEKeyboard::AppendChar);
NFS_BIND_CODE(0x0058dfd0, nfs::frontend::FEKeyboard::Backspace);
NFS_DIAGNOSTIC_CODE(0x0058dfd0, nfs::frontend::FEKeyboard::Backspace);
