#include "core/hook.h"
#include "game/memory/formatting/release_printf.h"
#include "game/memory/legacy/memory.h"
#include "platform/debug_break.h"

namespace nfs::memory {
// ECX is self and incoming EAX is part of the native reply on the unready path.
__attribute__((naked, noipa)) unsigned __attribute__((thiscall))
FastMem::ShutdownEntry(FastMem*) {
    asm volatile(
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[shutdown]\n\t"
        "addl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret"
        :
        : [shutdown] "i"(&ShutdownWithReply)
        : "memory");
}

// Remaining callers require the original physical reply registers and formal slots.
void* NFS_THISCALL FastMemAlloc(FastMem* self, unsigned size, const char*) {
    // Retain the accepted zero-size and failed-large-allocation policies.
    // Normal paths keep the original frame, reply registers and REP ordering.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"  // 0x005d29d0
        "mov ebx,DWORD PTR [esp+0x8]\n\t"  // 0x005d29d1
        "test ebx,ebx\n\t"
        "je .Lalloc_zero_%=\n\t"
        "cmp ebx,0x400\n\t"  // 0x005d29d5
        "push esi\n\t"  // 0x005d29db
        "push edi\n\t"  // 0x005d29dc
        "mov edi,ecx\n\t"  // 0x005d29dd
        "jbe .Lalloc_005d29f0_%=\n\t"  // 0x005d29df
        "push 0x0\n\t"  // 0x005d29e1
        "push ebx\n\t"  // 0x005d29e3
        "call " NFS_ASM_CODE(4610672) "\n\t"  // 0x005d29e4
        "add esp,0x8\n\t"  // 0x005d29e9
        "mov edx,eax\n\t"  // 0x005d29ec
        "test edx,edx\n\t"
        "je .Lalloc_005d2a1a_%=\n\t"
        "jmp .Lalloc_005d2a2a_%=\n\t"  // 0x005d29ee
        ".Lalloc_005d29f0_%=:\n\t"
        "lea esi,[ebx-0x1]\n\t"  // 0x005d29f0
        "shr esi,0x4\n\t"  // 0x005d29f3
        "cmp DWORD PTR [edi+esi*4],0x0\n\t"  // 0x005d29f6
        "jne .Lalloc_005d2a22_%=\n\t"  // 0x005d29fa
        "push esi\n\t"  // 0x005d29fc
        "mov ecx,edi\n\t"  // 0x005d29fd
        "call " NFS_ASM_CODE(6095952) "\n\t"  // 0x005d29ff
        "test al,al\n\t"  // 0x005d2a04
        "jne .Lalloc_005d2a22_%=\n\t"  // 0x005d2a06
        "push OFFSET FLAT:" NFS_ASM_AT(rdata_008A3534, +0x0, 0x008a3534) "\n\t"  // 0x005d2a08
        "call %P[report]\n\t"  // 0x005d2a0d
        "add esp,0x4\n\t"  // 0x005d2a12
        NFS_ASM_BREAK_INTO_DEBUGGER  // 0x005d2a15
        ".Lalloc_005d2a1a_%=:\n\t"
        "pop edi\n\t"  // 0x005d2a1a
        "pop esi\n\t"  // 0x005d2a1b
        "xor eax,eax\n\t"  // 0x005d2a1c
        "pop ebx\n\t"  // 0x005d2a1e
        "ret 0x8\n\t"  // 0x005d2a1f
        ".Lalloc_005d2a22_%=:\n\t"
        "mov edx,DWORD PTR [edi+esi*4]\n\t"  // 0x005d2a22
        "mov eax,DWORD PTR [edx]\n\t"  // 0x005d2a25
        "mov DWORD PTR [edi+esi*4],eax\n\t"  // 0x005d2a27
        ".Lalloc_005d2a2a_%=:\n\t"
        "mov ecx,ebx\n\t"  // 0x005d2a2a
        "mov esi,ecx\n\t"  // 0x005d2a2c
        "shr ecx,0x2\n\t"  // 0x005d2a2e
        "xor eax,eax\n\t"  // 0x005d2a31
        "mov edi,edx\n\t"  // 0x005d2a33
        "rep stos DWORD PTR es:[edi],eax\n\t"  // 0x005d2a35
        "mov ecx,esi\n\t"  // 0x005d2a37
        "and ecx,0x3\n\t"  // 0x005d2a39
        "rep stos BYTE PTR es:[edi],al\n\t"  // 0x005d2a3c
        "pop edi\n\t"  // 0x005d2a3e
        "pop esi\n\t"  // 0x005d2a3f
        "mov eax,edx\n\t"  // 0x005d2a40
        "pop ebx\n\t"  // 0x005d2a42
        "ret 0x8\n\t"  // 0x005d2a43
        ".Lalloc_zero_%=:\n\t"
        "pop ebx\n\t"
        "xor eax,eax\n\t"
        "ret 0x8\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        : [report] "i"(&ReleasePrintf),
          [breakpoint] "i"(&::nfs::platform::BreakIntoDebugger)
        : "eax", "edx", "cc", "memory");
    __builtin_unreachable();
}

bool NFS_THISCALL Refill_5d0450(void* self, unsigned bucket) {
    // Retain the bucket-range and failed-initialization lifetime guards.
    // Normal paths preserve true argument scratch writes and physical replies.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "cmp DWORD PTR [esp+0x4],0x40\n\t"
        "jae .Lrefill_invalid_%=\n\t"
        "push ecx\n\t"  // 0x005d0450
        "push ebp\n\t"  // 0x005d0451
        "push esi\n\t"  // 0x005d0452
        "mov esi,ecx\n\t"  // 0x005d0453
        "mov al,BYTE PTR [esi+0x10c]\n\t"  // 0x005d0455
        "test al,al\n\t"  // 0x005d045b
        "push edi\n\t"  // 0x005d045d
        "jne .Lrefill_005d0465_%=\n\t"  // 0x005d045e
        "call " NFS_ASM_CODE(6095424) "\n\t"  // 0x005d0460
        "cmp BYTE PTR [esi+0x10c],0x0\n\t"
        "je .Lrefill_init_failed_%=\n\t"
        ".Lrefill_005d0465_%=:\n\t"
        "mov ebp,DWORD PTR [esp+0x14]\n\t"  // 0x005d0465
        "lea edi,[ebp+0x1]\n\t"  // 0x005d0469
        "shl edi,0x4\n\t"  // 0x005d046c
        "lea eax,[edi-0x1]\n\t"  // 0x005d046f
        "test edi,eax\n\t"  // 0x005d0472
        "mov DWORD PTR [esp+0xc],edi\n\t"  // 0x005d0474
        "mov DWORD PTR [esp+0x14],eax\n\t"  // 0x005d0478
        "jne .Lrefill_005d0509_%=\n\t"  // 0x005d047c
        "test ebp,ebp\n\t"  // 0x005d0482
        "jbe .Lrefill_005d04a0_%=\n\t"  // 0x005d0484
        "test BYTE PTR [esi+0x118],0x1f\n\t"  // 0x005d0486
        "je .Lrefill_005d04a0_%=\n\t"  // 0x005d048d
        "push 0x10\n\t"  // 0x005d048f
        "mov ecx,esi\n\t"  // 0x005d0491
        "call " NFS_ASM_CODE(6095776) "\n\t"  // 0x005d0493
        "test al,al\n\t"  // 0x005d0498
        "je .Lrefill_005d0518_%=\n\t"  // 0x005d049a
        ".Lrefill_005d04a0_%=:\n\t"
        "cmp ebp,0x1\n\t"  // 0x005d04a0
        "jbe .Lrefill_005d04d4_%=\n\t"  // 0x005d04a3
        "test BYTE PTR [esi+0x118],0x3f\n\t"  // 0x005d04a5
        "mov edi,0x3\n\t"  // 0x005d04ac
        "je .Lrefill_005d04d0_%=\n\t"  // 0x005d04b1
        ".Lrefill_005d04b3_%=:\n\t"
        "mov eax,edi\n\t"  // 0x005d04b3
        "dec edi\n\t"  // 0x005d04b5
        "test eax,eax\n\t"  // 0x005d04b6
        "jbe .Lrefill_005d04d0_%=\n\t"  // 0x005d04b8
        "push 0x20\n\t"  // 0x005d04ba
        "mov ecx,esi\n\t"  // 0x005d04bc
        "call " NFS_ASM_CODE(6095776) "\n\t"  // 0x005d04be
        "test al,al\n\t"  // 0x005d04c3
        "je .Lrefill_005d0518_%=\n\t"  // 0x005d04c5
        "test BYTE PTR [esi+0x118],0x3f\n\t"  // 0x005d04c7
        "jne .Lrefill_005d04b3_%=\n\t"  // 0x005d04ce
        ".Lrefill_005d04d0_%=:\n\t"
        "mov edi,DWORD PTR [esp+0xc]\n\t"  // 0x005d04d0
        ".Lrefill_005d04d4_%=:\n\t"
        "cmp ebp,0x3\n\t"  // 0x005d04d4
        "jbe .Lrefill_005d0509_%=\n\t"  // 0x005d04d7
        "mov eax,DWORD PTR [esp+0x14]\n\t"  // 0x005d04d9
        "mov ecx,DWORD PTR [esi+0x118]\n\t"  // 0x005d04dd
        "and eax,0x7f\n\t"  // 0x005d04e3
        "test eax,ecx\n\t"  // 0x005d04e6
        "mov DWORD PTR [esp+0x14],eax\n\t"  // 0x005d04e8
        "je .Lrefill_005d0509_%=\n\t"  // 0x005d04ec
        "mov edi,edi\n\t"  // 0x005d04ee
        ".Lrefill_005d04f0_%=:\n\t"
        "push 0x40\n\t"  // 0x005d04f0
        "mov ecx,esi\n\t"  // 0x005d04f2
        "call " NFS_ASM_CODE(6095776) "\n\t"  // 0x005d04f4
        "test al,al\n\t"  // 0x005d04f9
        "je .Lrefill_005d0518_%=\n\t"  // 0x005d04fb
        "mov ecx,DWORD PTR [esp+0x14]\n\t"  // 0x005d04fd
        "test DWORD PTR [esi+0x118],ecx\n\t"  // 0x005d0501
        "jne .Lrefill_005d04f0_%=\n\t"  // 0x005d0507
        ".Lrefill_005d0509_%=:\n\t"
        "push edi\n\t"  // 0x005d0509
        "mov ecx,esi\n\t"  // 0x005d050a
        "call " NFS_ASM_CODE(6095776) "\n\t"  // 0x005d050c
        "pop edi\n\t"  // 0x005d0511
        "pop esi\n\t"  // 0x005d0512
        "pop ebp\n\t"  // 0x005d0513
        "pop ecx\n\t"  // 0x005d0514
        "ret 0x4\n\t"  // 0x005d0515
        ".Lrefill_005d0518_%=:\n\t"
        "pop edi\n\t"  // 0x005d0518
        "pop esi\n\t"  // 0x005d0519
        "xor al,al\n\t"  // 0x005d051a
        "pop ebp\n\t"  // 0x005d051c
        "pop ecx\n\t"  // 0x005d051d
        "ret 0x4\n\t"  // 0x005d051e
        ".Lrefill_init_failed_%=:\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "xor eax,eax\n\t"
        "pop ebp\n\t"
        "pop ecx\n\t"
        "ret 0x4\n\t"
        ".Lrefill_invalid_%=:\n\t"
        "xor eax,eax\n\t"
        "ret 0x4\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory");
    __builtin_unreachable();
}
}

NFS_BIND_CODE(0x005d02e0, nfs::memory::FastMem::ShutdownEntry);
NFS_DIAGNOSTIC_CODE(0x005d02e0, nfs::memory::FastMem::ShutdownEntry);
NFS_BIND_CODE(0x005d29d0, nfs::memory::FastMemAlloc);
NFS_DIAGNOSTIC_CODE(0x005d29d0, nfs::memory::FastMemAlloc);
NFS_BIND_CODE(0x005d0450, nfs::memory::Refill_5d0450);
NFS_DIAGNOSTIC_CODE(0x005d0450, nfs::memory::Refill_5d0450);
