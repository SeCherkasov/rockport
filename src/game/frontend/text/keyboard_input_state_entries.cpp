#include "game/frontend/text/fekeyboard.h"
#include "core/hook.h"

namespace nfs::frontend {
void NFS_THISCALL FEKeyboard_UpdateVisuals(void*);
extern "C" unsigned NFS_THISCALL KeyboardEditKeypadReply(FEKeyboard*);
extern "C" const unsigned char* __attribute__((noipa, force_align_arg_pointer))
KeyboardBeginMove(FEKeyboard* self, const volatile int* originalDelta) {
    return self->BeginCursorMove(*originalDelta);
}
extern "C" unsigned long long __attribute__((noipa, force_align_arg_pointer))
KeyboardInspectMove(FEKeyboard* self, const unsigned char* text) {
    return self->InspectCursorBound(text);
}
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
KeyboardChangeCaps(FEKeyboard* self) { return self->ChangeCapsLock(); }
extern "C" void __attribute__((noipa, force_align_arg_pointer))
KeyboardChangeLayout(FEKeyboard* self, volatile unsigned* soundArgument) {
    self->ChangeLayoutModifier(*soundArgument);
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
FEKeyboard::MoveCursor(FEKeyboard*, int) {
    asm volatile(
        // Leave S-4 untouched until the cursor stores and held buffer read.
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tleal 12(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[begin]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[clamp]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        // EAX is the held length and EDX the held signed comparison. Native
        // restores actual S-4 before publishing a clamped caret (596131/134).
        "testl %%edx, %%edx\n\tjz 1f\n\tmovl %%eax, 48(%%ecx)\n\t1:\n\t"
        // The accepted full-EAX bridge occupies the native final CALL home.
        "call %P[refreshReply]\n\tret $4\n\t"
        :: [begin] "i"(&KeyboardBeginMove), [clamp] "i"(&KeyboardInspectMove),
           [refreshReply] "i"(&KeyboardEditKeypadReply) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
FEKeyboard::ToggleCapsLock(FEKeyboard*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[change]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tcmpl $5, %%eax\n\tje 1f\n\t"
        "jmp %P[refresh]\n\t1: ret\n\t"
        :: [change] "i"(&KeyboardChangeCaps),
           [refresh] "i"(&FEKeyboard_UpdateVisuals) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
FEKeyboard::ToggleLayoutModifier(FEKeyboard*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl %%ecx, %%esi\n\tsubl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp, %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[change]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl %%esi, %%ecx\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "jmp %P[refresh]\n\t"
        :: [change] "i"(&KeyboardChangeLayout),
           [refresh] "i"(&FEKeyboard_UpdateVisuals) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00596100, nfs::frontend::FEKeyboard::MoveCursor);
NFS_DIAGNOSTIC_CODE(0x00596100, nfs::frontend::FEKeyboard::MoveCursor);
NFS_BIND_CODE(0x00596140, nfs::frontend::FEKeyboard::ToggleCapsLock);
NFS_DIAGNOSTIC_CODE(0x00596140, nfs::frontend::FEKeyboard::ToggleCapsLock);
NFS_BIND_CODE(0x00596190, nfs::frontend::FEKeyboard::ToggleLayoutModifier);
NFS_DIAGNOSTIC_CODE(0x00596190, nfs::frontend::FEKeyboard::ToggleLayoutModifier);
