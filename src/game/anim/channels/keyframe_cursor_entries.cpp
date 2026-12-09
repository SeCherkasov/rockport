#include "game/anim/channels/keyframe_cursor.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"

extern "C" __attribute__((noipa, force_align_arg_pointer)) unsigned long long
KeyframeCursorBody(volatile unsigned* frame, unsigned channel, int wanted) {
    return nfs::anim::KeyframeCursor::Run(frame, channel, wanted);
}

namespace nfs::anim {
__attribute__((naked)) int NFS_THISCALL KeyframeCursor::Find(void*, float) {
    asm volatile(
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "flds 8(%%esp)\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "mov %%ecx,%%esi\n\t"
        // Accepted ST0 conversion boundary, with the native actual frame
        // and load-before-saves order. No extra float/CW conversion.
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "mov %%eax,%%edi\n\t"
        "mov %%esp,%%edx\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        ".cfi_remember_state\n\t"
        "test %%edx,%%edx\n\t"
        "jnz 1f\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "inc %%eax\n\t"
        "jmp 2f\n\t"
        ".cfi_restore_state\n\t"
        "1:\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "xor %%eax,%%eax\n\t"
        "2:\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ecx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret $4\n\t"
        : : [body] "i"(&KeyframeCursorBody) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0048fe20, nfs::anim::KeyframeCursor::Find);
NFS_DIAGNOSTIC_CODE(0x0048fe20, nfs::anim::KeyframeCursor::Find);
