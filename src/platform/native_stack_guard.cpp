#include "platform/native_stack_guard.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::platform {

// 0x007C94B0: touch each page in descending order before moving ESP.
NFS_TAKES_EAX_CDECL __attribute__((naked)) void ProbeStackPages() {
    __asm__ volatile(
        "cmpl $0x1000,%eax\n\t"
        "jae 1f\n\t"
        "negl %eax\n\t"
        "addl %esp,%eax\n\t"
        "addl $0x4,%eax\n\t"
        "testl %eax,(%eax)\n\t"
        "xchgl %eax,%esp\n\t"
        "movl (%eax),%eax\n\t"
        "pushl %eax\n\t"
        "ret\n"
        "1:\n\t"
        "pushl %ecx\n\t"
        "leal 0x8(%esp),%ecx\n"
        "2:\n\t"
        "subl $0x1000,%ecx\n\t"
        "subl $0x1000,%eax\n\t"
        "testl %eax,(%ecx)\n\t"
        "cmpl $0x1000,%eax\n\t"
        "jae 2b\n\t"
        "subl %eax,%ecx\n\t"
        "movl %esp,%eax\n\t"
        "testl %eax,(%ecx)\n\t"
        "movl %ecx,%esp\n\t"
        "movl (%eax),%ecx\n\t"
        "movl 0x4(%eax),%eax\n\t"
        "pushl %eax\n\t"
        "ret");
}

// Restores the guard page after native stack overflow. The four virtual
// memory and system info slots resolve to their platform import adapters.
// 0x007E3630..0x007E3779: no arguments, full natural EAX, bare RET.
// The native probe address is entry ESP - 0x6C, not an arbitrary local.
// Keep the probe and frame because page alignment controls VirtualProtect.
__attribute__((naked, noipa)) int RestoreStackGuardPage() {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push     ebp\n\t"  // 0x007E3630
        "mov      ebp,esp\n\t"  // 0x007E3631
        "sub      esp,0x64\n\t"  // 0x007E3633
        "mov      eax,0x4\n\t"  // 0x007E3636
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"  // 0x007E363B
        "mov      DWORD PTR [ebp-0x64],esp\n\t"  // 0x007E3640
        "mov      eax,DWORD PTR [ebp-0x64]\n\t"  // 0x007E3643
        "mov      DWORD PTR [ebp-0x10],eax\n\t"  // 0x007E3646
        "push     0x1c\n\t"  // 0x007E3649
        "lea      ecx,[ebp-0x58]\n\t"  // 0x007E364B
        "push     ecx\n\t"  // 0x007E364E
        "mov      edx,DWORD PTR [ebp-0x10]\n\t"  // 0x007E364F
        "push     edx\n\t"  // 0x007E3652
        "call     DWORD PTR [" NFS_ASM_IMPORT(VirtualQuery) "]\n\t"  // 0x007E3653
        "test     eax,eax\n\t"  // 0x007E3659
        "jne .Lreset_stack_7e3664_%=\n\t"  // 0x007E365B
        "xor      eax,eax\n\t"  // 0x007E365D
        "jmp .Lreset_stack_7e3772_%=\n\t"  // 0x007E365F
        ".Lreset_stack_7e3664_%=:\n\t"
        "mov      eax,DWORD PTR [ebp-0x54]\n\t"  // 0x007E3664
        "mov      DWORD PTR [ebp-0x60],eax\n\t"  // 0x007E3667
        "lea      ecx,[ebp-0x3c]\n\t"  // 0x007E366A
        "push     ecx\n\t"  // 0x007E366D
        "call     DWORD PTR [" NFS_ASM_IMPORT(GetSystemInfo) "]\n\t"  // 0x007E366E
        "mov      edx,DWORD PTR [ebp-0x38]\n\t"  // 0x007E3674
        "mov      DWORD PTR [ebp-0x18],edx\n\t"  // 0x007E3677
        "mov      eax,DWORD PTR [ebp-0x18]\n\t"  // 0x007E367A
        "sub      eax,0x1\n\t"  // 0x007E367D
        "not      eax\n\t"  // 0x007E3680
        "and      eax,DWORD PTR [ebp-0x10]\n\t"  // 0x007E3682
        "sub      eax,DWORD PTR [ebp-0x18]\n\t"  // 0x007E3685
        "mov      DWORD PTR [ebp-0x14],eax\n\t"  // 0x007E3688
        "mov      ecx,DWORD PTR [" NFS_ASM_AT(bss_009BAA20, +0x0, 0x009baa20) "]\n\t"  // 0x007E368B
        "sub      ecx,0x1\n\t"  // 0x007E3691
        "neg      ecx\n\t"  // 0x007E3694
        "sbb      ecx,ecx\n\t"  // 0x007E3696
        "and      ecx,0xfffffff1\n\t"  // 0x007E3698
        "add      ecx,0x11\n\t"  // 0x007E369B
        "imul     ecx,DWORD PTR [ebp-0x18]\n\t"  // 0x007E369E
        "add      ecx,DWORD PTR [ebp-0x60]\n\t"  // 0x007E36A2
        "mov      DWORD PTR [ebp-0x8],ecx\n\t"  // 0x007E36A5
        "mov      edx,DWORD PTR [ebp-0x14]\n\t"  // 0x007E36A8
        "cmp      edx,DWORD PTR [ebp-0x8]\n\t"  // 0x007E36AB
        "jae .Lreset_stack_7e36b7_%=\n\t"  // 0x007E36AE
        "xor      eax,eax\n\t"  // 0x007E36B0
        "jmp .Lreset_stack_7e3772_%=\n\t"  // 0x007E36B2
        ".Lreset_stack_7e36b7_%=:\n\t"
        "cmp      DWORD PTR [" NFS_ASM_AT(bss_009BAA20, +0x0, 0x009baa20) "],0x1\n\t"  // 0x007E36B7
        "je .Lreset_stack_7e373d_%=\n\t"  // 0x007E36BE
        "mov      eax,DWORD PTR [ebp-0x60]\n\t"  // 0x007E36C0
        "mov      DWORD PTR [ebp-0x5c],eax\n\t"  // 0x007E36C3
        ".Lreset_stack_7e36c6_%=:\n\t"
        "push     0x1c\n\t"  // 0x007E36C6
        "lea      ecx,[ebp-0x58]\n\t"  // 0x007E36C8
        "push     ecx\n\t"  // 0x007E36CB
        "mov      edx,DWORD PTR [ebp-0x5c]\n\t"  // 0x007E36CC
        "push     edx\n\t"  // 0x007E36CF
        "call     DWORD PTR [" NFS_ASM_IMPORT(VirtualQuery) "]\n\t"  // 0x007E36D0
        "test     eax,eax\n\t"  // 0x007E36D6
        "jne .Lreset_stack_7e36e1_%=\n\t"  // 0x007E36D8
        "xor      eax,eax\n\t"  // 0x007E36DA
        "jmp .Lreset_stack_7e3772_%=\n\t"  // 0x007E36DC
        ".Lreset_stack_7e36e1_%=:\n\t"
        "mov      eax,DWORD PTR [ebp-0x5c]\n\t"  // 0x007E36E1
        "add      eax,DWORD PTR [ebp-0x4c]\n\t"  // 0x007E36E4
        "mov      DWORD PTR [ebp-0x5c],eax\n\t"  // 0x007E36E7
        "mov      ecx,DWORD PTR [ebp-0x48]\n\t"  // 0x007E36EA
        "and      ecx,0x1000\n\t"  // 0x007E36ED
        "je .Lreset_stack_7e36c6_%=\n\t"  // 0x007E36F3
        "mov      edx,DWORD PTR [ebp-0x58]\n\t"  // 0x007E36F5
        "mov      DWORD PTR [ebp-0x5c],edx\n\t"  // 0x007E36F8
        "mov      eax,DWORD PTR [ebp-0x44]\n\t"  // 0x007E36FB
        "and      eax,0x100\n\t"  // 0x007E36FE
        "je .Lreset_stack_7e370c_%=\n\t"  // 0x007E3703
        "mov      eax,0x1\n\t"  // 0x007E3705
        "jmp .Lreset_stack_7e3772_%=\n\t"  // 0x007E370A
        ".Lreset_stack_7e370c_%=:\n\t"
        "mov      ecx,DWORD PTR [ebp-0x14]\n\t"  // 0x007E370C
        "cmp      ecx,DWORD PTR [ebp-0x5c]\n\t"  // 0x007E370F
        "jae .Lreset_stack_7e3718_%=\n\t"  // 0x007E3712
        "xor      eax,eax\n\t"  // 0x007E3714
        "jmp .Lreset_stack_7e3772_%=\n\t"  // 0x007E3716
        ".Lreset_stack_7e3718_%=:\n\t"
        "mov      edx,DWORD PTR [ebp-0x5c]\n\t"  // 0x007E3718
        "cmp      edx,DWORD PTR [ebp-0x8]\n\t"  // 0x007E371B
        "jae .Lreset_stack_7e3726_%=\n\t"  // 0x007E371E
        "mov      eax,DWORD PTR [ebp-0x8]\n\t"  // 0x007E3720
        "mov      DWORD PTR [ebp-0x5c],eax\n\t"  // 0x007E3723
        ".Lreset_stack_7e3726_%=:\n\t"
        "push     0x4\n\t"  // 0x007E3726
        "push     0x1000\n\t"  // 0x007E3728
        "mov      ecx,DWORD PTR [ebp-0x18]\n\t"  // 0x007E372D
        "push     ecx\n\t"  // 0x007E3730
        "mov      edx,DWORD PTR [ebp-0x5c]\n\t"  // 0x007E3731
        "push     edx\n\t"  // 0x007E3734
        "call     DWORD PTR [" NFS_ASM_IMPORT(VirtualAlloc) "]\n\t"  // 0x007E3735
        "jmp .Lreset_stack_7e3743_%=\n\t"  // 0x007E373B
        ".Lreset_stack_7e373d_%=:\n\t"
        "mov      eax,DWORD PTR [ebp-0x14]\n\t"  // 0x007E373D
        "mov      DWORD PTR [ebp-0x5c],eax\n\t"  // 0x007E3740
        ".Lreset_stack_7e3743_%=:\n\t"
        "mov      ecx,DWORD PTR [" NFS_ASM_AT(bss_009BAA20, +0x0, 0x009baa20) "]\n\t"  // 0x007E3743
        "sub      ecx,0x1\n\t"  // 0x007E3749
        "neg      ecx\n\t"  // 0x007E374C
        "sbb      ecx,ecx\n\t"  // 0x007E374E
        "and      ecx,0x103\n\t"  // 0x007E3750
        "add      ecx,0x1\n\t"  // 0x007E3756
        "mov      DWORD PTR [ebp-0x4],ecx\n\t"  // 0x007E3759
        "lea      edx,[ebp-0xc]\n\t"  // 0x007E375C
        "push     edx\n\t"  // 0x007E375F
        "mov      eax,DWORD PTR [ebp-0x4]\n\t"  // 0x007E3760
        "push     eax\n\t"  // 0x007E3763
        "mov      ecx,DWORD PTR [ebp-0x18]\n\t"  // 0x007E3764
        "push     ecx\n\t"  // 0x007E3767
        "mov      edx,DWORD PTR [ebp-0x5c]\n\t"  // 0x007E3768
        "push     edx\n\t"  // 0x007E376B
        "call     DWORD PTR [" NFS_ASM_IMPORT(VirtualProtect) "]\n\t"  // 0x007E376C
        ".Lreset_stack_7e3772_%=:\n\t"
        "lea      esp,[ebp-0x64]\n\t"  // 0x007E3772
        "mov      esp,ebp\n\t"  // 0x007E3775
        "pop      ebp\n\t"  // 0x007E3777
        "ret\n\t"  // 0x007E3778
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::platform

NFS_DIAGNOSTIC_CODE(0x007E3630, nfs::platform::RestoreStackGuardPage);
