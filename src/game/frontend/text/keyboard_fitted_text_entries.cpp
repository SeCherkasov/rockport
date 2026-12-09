#include "game/frontend/text/keyboard_fitted_text.h"

#include "core/hook.h"

namespace nfs::frontend {
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
KeyboardFittedPrepareBody(FEKeyboard* self, volatile KeyboardFittedTextFrame* frame,
                          volatile KeyboardFittedPreparation* packet) {
    return self->PrepareFittedTextBorrowed(*frame, *packet);
}
extern "C" void __attribute__((noipa, force_align_arg_pointer))
KeyboardFittedPublishBody(FEKeyboard* self, volatile KeyboardFittedTextFrame* frame,
                          volatile KeyboardFittedMeasurePacket* packet) {
    self->FitAndPublishTextBorrowed(*frame, *packet);
}

// The accepted font entry receives its documented four-word packet and leaves
// width in ST0. Consume ST0 before any spill; ESI/EDI are stable private pointers.
extern "C" unsigned __attribute__((naked, noipa)) KeyboardFittedMeasureStatus(
    void*, const volatile KeyboardFittedMeasurePacket*, const volatile float*) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "pushl %edi\n\t.cfi_offset %edi, -12\n\t"
        "pushl %esi\n\t.cfi_offset %esi, -16\n\tandl $-16, %esp\n\t"
        "movl 8(%ebp), %ecx\n\tmovl 12(%ebp), %esi\n\tmovl 16(%ebp), %edi\n\t"
        "pushl 12(%esi)\n\tpushl 8(%esi)\n\tpushl 4(%esi)\n\tpushl 0(%esi)\n\t"
        "call " NFS_ASM_CODE(5792048) "\n\tfcomps (%edi)\n\tfnstsw %ax\n\t"
        "leal -8(%ebp), %esp\n\tpopl %esi\n\t.cfi_restore %esi\n\t"
        "popl %edi\n\t.cfi_restore %edi\n\tleave\n\t"
        ".cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}

// Capture the full physical reply of the accepted keyboard-settle entry. Its
// undocumented original residue equivalence and private homes remain qualified.
extern "C" unsigned NFS_THISCALL __attribute__((naked, noipa))
KeyboardFittedSettleReply(void*) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\tandl $-16, %esp\n\t"
        "call " NFS_ASM_CODE(5756080) "\n\tleave\n\t"
        ".cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
FEKeyboard::PublishFittedText(FEKeyboard*) {
    asm volatile(
        "subl $384, %%esp\n\t.cfi_adjust_cfa_offset 384\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -392\n\t"
        "movl %%ecx, %%esi\n\tleal 4(%%esp), %%eax\n\t"
        "subl $20, %%esp\n\t.cfi_adjust_cfa_offset 20\n\tmovl %%esp, %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[prepare]\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "addl $20, %%esp\n\t.cfi_adjust_cfa_offset -20\n\ttestl %%eax, %%eax\n\tjnz 1f\n\t"
        // These three actual saves happen only after widening returns.
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx, -396\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -400\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -404\n\t"
        "leal 16(%%esp), %%eax\n\tsubl $16, %%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "movl %%esp, %%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[publish]\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "addl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebp\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\t"
        "1: movl %%esi, %%ecx\n\tcall %P[settle]\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "addl $384, %%esp\n\t.cfi_adjust_cfa_offset -384\n\tret\n\t"
        :: [prepare] "i"(&KeyboardFittedPrepareBody),
           [publish] "i"(&KeyboardFittedPublishBody),
           [settle] "i"(&KeyboardFittedSettleReply) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058de40, nfs::frontend::FEKeyboard::PublishFittedText);
NFS_DIAGNOSTIC_CODE(0x0058de40, nfs::frontend::FEKeyboard::PublishFittedText);
