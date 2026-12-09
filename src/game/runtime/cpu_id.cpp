#include "game/runtime/processor_features.h"
#include "core/hook.h"

namespace nfs::runtime {
CpuIdRegisters CpuId::Query(unsigned leaf, unsigned subleaf) {
    CpuIdRegisters result;
    asm volatile("cpuid" : "=a"(result.eax), "=b"(result.ebx),
                 "=c"(result.ecx), "=d"(result.edx)
                 : "a"(leaf), "c"(subleaf) : "memory");
    return result;
}

// These fronts retain flag state, implicit ECX inputs and native register replies.
__attribute__((naked, noipa)) unsigned CpuId::ProbeLeavingIdToggled() {
    asm volatile(
        "pushl %ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-12\n\t"
        "pushfl\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "popl %eax\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "movl %eax,%ebx\n\t"
        "xorl $0x200000,%eax\n\t"
        "pushl %eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "popfl\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pushfl\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "popl %eax\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "xorl %ebx,%eax\n\t"
        "movl %eax,4(%esp)\n\t"
        "movl 4(%esp),%eax\n\t"
        "testl %eax,%eax\n\t"
        "setne %al\n\t"
        "popl %ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "popl %ecx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
    );
}

__attribute__((naked, noipa)) unsigned CpuId::ProbeRestoringFlags() {
    asm volatile(
        "pushfl\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-12\n\t"
        "movl %esp,%ebp\n\t"
        ".cfi_def_cfa 5,12\n\t"
        "subl $0x20,%esp\n\t"
        "pushfl\n\t"
        "popl %eax\n\t"
        "movl %eax,%ecx\n\t"
        "xorl $0x200000,%eax\n\t"
        "pushl %eax\n\t"
        "popfl\n\t"
        "pushfl\n\t"
        "popl %eax\n\t"
        "xorl %ecx,%eax\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        ".cfi_def_cfa 4,8\n\t"
        ".cfi_restore 5\n\t"
        "popfl\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
    );
}

__attribute__((naked, noipa)) int CpuId::HasCyrixFlags() {
    asm volatile(
        "pushl %ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "xorl %eax,%eax\n\t"
        "sahf\n\t"
        "movl $5,%eax\n\t"
        "movl $2,%ebx\n\t"
        "divb %bl\n\t"
        "lahf\n\t"
        "cmpb $2,%ah\n\t"
        "movl $0,%eax\n\t"
        "jne 1f\n\t"
        "movl $1,%eax\n\t"
        "1:\n\t"
        "popl %ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "ret\n\t"
    );
}

__attribute__((naked, noipa)) unsigned CpuId::ProbeSavedRegisters() {
    asm volatile(
        "pushl %ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %esp,%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl %ecx\n\t"
        "pushl %ebx\n\t"
        ".cfi_offset 3,-16\n\t"
        "pushl %ecx\n\t"
        ".cfi_offset 1,-20\n\t"
        "pushfl\n\t"
        "pushl %ebx\n\t"
        "movl %esp,%ebx\n\t"
        "subl $0x20,%esp\n\t"
        "pushfl\n\t"
        "popl %eax\n\t"
        "movl %eax,%ecx\n\t"
        "xorl $0x200000,%eax\n\t"
        "pushl %eax\n\t"
        "popfl\n\t"
        "pushfl\n\t"
        "popl %eax\n\t"
        "xorl %ecx,%eax\n\t"
        "movl %eax,-4(%ebp)\n\t"
        "movl %ebx,%esp\n\t"
        "popl %ebx\n\t"
        "popfl\n\t"
        "popl %ecx\n\t"
        ".cfi_restore 1\n\t"
        "movl -4(%ebp),%eax\n\t"
        "popl %ebx\n\t"
        ".cfi_restore 3\n\t"
        "leave\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
    );
}

__attribute__((naked, noipa)) void CpuId::ReadRegisterOrder(CpuIdRegisters*, unsigned) {
    asm volatile(
        "pushl %ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "pushl %esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "pushl %edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "pushl %eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 0,-20\n\t"
        "pushl %ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 1,-28\n\t"
        "pushl %edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 2,-32\n\t"
        "pushl %esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "movl 44(%esp),%eax\n\t"
        "cpuid\n\t"
        "movl 40(%esp),%esi\n\t"
        "movl %eax,0(%esi)\n\t"
        "movl %ebx,4(%esi)\n\t"
        "movl %ecx,8(%esi)\n\t"
        "movl %edx,12(%esi)\n\t"
        "popl %edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "popl %esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "popl %edx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 2\n\t"
        "popl %ecx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 1\n\t"
        "popl %ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "popl %eax\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 0\n\t"
        "popl %edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "popl %esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "popl %ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "ret\n\t"
    );
}

} // namespace nfs::runtime

NFS_DIAGNOSTIC_CODE(0x006caf60, nfs::runtime::CpuId::ProbeLeavingIdToggled);
NFS_DIAGNOSTIC_CODE(0x007ec8ef, nfs::runtime::CpuId::ProbeRestoringFlags);
NFS_DIAGNOSTIC_CODE(0x007ec926, nfs::runtime::CpuId::HasCyrixFlags);
NFS_DIAGNOSTIC_CODE(0x00825b1c, nfs::runtime::CpuId::ProbeSavedRegisters);
NFS_DIAGNOSTIC_CODE(0x00825b46, nfs::runtime::CpuId::ReadRegisterOrder);
