#include "game/frontend/text/fekeyboard.h"
#include "core/hook.h"

namespace nfs::frontend {
extern "C" unsigned NFS_THISCALL __attribute__((naked, noipa))
KeyboardDestroyBaseReply(void*) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\t"
        "call " NFS_ASM_CODE(5710688) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}
extern "C" void* __attribute__((noipa, force_align_arg_pointer))
KeyboardReleaseBody(FEKeyboard* self, const volatile unsigned char* lateFlags,
                    volatile unsigned* releaseArgument) {
    return self->ReleaseStorageBorrowed(*lateFlags, *releaseArgument);
}
void* NFS_THISCALL __attribute__((naked, noipa)) FEKeyboard::Delete(FEKeyboard*, unsigned) {
    asm volatile(
        // Actual native saved ESI at S-4 and destructor call return home at S-8.
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl %%ecx, %%esi\n\tcall %P[destroy]\n\t"
        // Reserve the native conditional release argument, without publishing it
        // before the late low-byte read of original S4 in the C++ release stage.
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp, %%eax\n\tleal 12(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4\n\t"
        :: [destroy] "i"(&FEKeyboard::Destroy), [body] "i"(&KeyboardReleaseBody) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x005a18e0, nfs::frontend::FEKeyboard::Destroy);
NFS_DIAGNOSTIC_CODE(0x005a18e0, nfs::frontend::FEKeyboard::Destroy);
NFS_BIND_CODE(0x005a18c0, nfs::frontend::FEKeyboard::Delete);
NFS_DIAGNOSTIC_CODE(0x005a18c0, nfs::frontend::FEKeyboard::Delete);
