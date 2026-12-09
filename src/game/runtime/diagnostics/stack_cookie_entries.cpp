#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/runtime/security_cookie_storage.h"
#include "core/hook.h"

namespace nfs::runtime {

// 0x007D6CB0: the native cookie arrives in ECX; the gate has no stack words.
// Preserve the caller's EAX and the original CMP flags on both outgoing paths.
void NFS_THISCALL __attribute__((naked, noipa)) StackCookie::CheckNative([[maybe_unused]] unsigned saved) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "cmp ecx,DWORD PTR [" NFS_ASM_SECURITY_COOKIE_WORD "]\n\t"
        "jne .Lguardcookie_failure_%=\n\t"
        "ret\n\t"
        ".Lguardcookie_failure_%=:\n\t"
        "jmp %c[overrun]\n\t"
        ".att_syntax prefix"
        :
        : [overrun] "i"(&SecurityFailureReport::ReportOverrun)
        : "cc", "memory");
}

}  // namespace nfs::runtime

NFS_DIAGNOSTIC_CODE(0x007d6cb0, nfs::runtime::StackCookie::CheckNative);
