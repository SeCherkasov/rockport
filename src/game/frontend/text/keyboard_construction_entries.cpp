#include "game/frontend/text/keyboard_construction.h"
#include "core/hook.h"

namespace nfs::frontend {
extern "C" void* __attribute__((noipa, force_align_arg_pointer))
KeyboardConstructBody(FEKeyboard* self, void* heldSetup, KeyboardConstructionFrame* frame) {
    return self->ConstructBorrowed(heldSetup, *frame);
}
void* NFS_THISCALL __attribute__((naked, noipa))
FEKeyboard::Construct(FEKeyboard*, void*) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        // Native SEH handler/control words are private metadata, not replayed FS.
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -24\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -28\n\t"
        "movl 28(%%esp), %%edi\n\tmovl %%ecx, %%esi\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp, %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "addl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\tret $4\n\t"
        :: [body] "i"(&KeyboardConstructBody) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x005a1840, nfs::frontend::FEKeyboard::Construct);
NFS_DIAGNOSTIC_CODE(0x005a1840, nfs::frontend::FEKeyboard::Construct);
