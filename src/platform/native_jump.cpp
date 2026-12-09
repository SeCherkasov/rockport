#include "platform/native_jump.h"
#include "platform/native_seh_unwind.h"
#include "platform/runtime_cleanup.h"

namespace nfs::platform {
namespace {
struct ReadProbe {
    const void* address;
    int succeeded = 0;
};

void ReadWord(void* payload) {
    auto& probe = *static_cast<ReadProbe*>(payload);
    unsigned discarded;
    // Read the entire cookie word, including when it straddles a page.
    asm volatile("movl (%1), %0" : "=r"(discarded) : "r"(probe.address) : "memory");
    probe.succeeded = 1;
}

// 0x007DACB0: only an access violation becomes a failed read.
int __attribute__((noipa)) NFS_STDCALL TryReadJumpCookie(const void* address) {
    ReadProbe probe{address};
    RunWithRuntimeExceptionFilter(ReadWord, [](void* pointers, void*) {
        return RuntimeExceptionCode(pointers) == 0xc0000005u ? 1 : 0;
    }, &probe);
    return probe.succeeded;
}
}  // namespace

// 0x007CA628, as called at 0x006069E3: save the caller's frame and return PC.
// Lua supplies zero extra unwind arguments, so the scope is taken directly
// from the registration and the optional unwind callback remains null.
__attribute__((naked, noipa)) int CaptureJumpContext(NativeJumpContext*, int) {
    asm volatile(
        "movl 0x4(%esp),%edx\n\t"
        "movl %ebp,(%edx)\n\t"
        "movl %ebx,0x4(%edx)\n\t"
        "movl %edi,0x8(%edx)\n\t"
        "movl %esi,0xc(%edx)\n\t"
        "movl %esp,0x10(%edx)\n\t"
        "movl (%esp),%eax\n\t"
        "movl %eax,0x14(%edx)\n\t"
        "movl $0x56433230,0x20(%edx)\n\t"
        "movl $0x0,0x24(%edx)\n\t"
        "movl %fs:0x0,%eax\n\t"
        "movl %eax,0x18(%edx)\n\t"
        "cmpl $0xffffffff,%eax\n\t"
        "jne 1f\n\t"
        "movl $0xffffffff,0x1c(%edx)\n\t"
        "jmp 2f\n"
        "1:\n\t"
        "movl 0x8(%esp),%ecx\n\t"
        "movl 0xc(%eax),%eax\n\t"
        "movl %eax,0x1c(%edx)\n"
        "2:\n\t"
        "subl %eax,%eax\n\t"
        "ret");
}

// 0x007CA5AC: host longjmp does not walk the game's FS registration chain.
// Keep EBP set to the protected caller before unwinding, and preserve the
// cookie check, fallback scope walk and notification before restoring ESP.
[[noreturn]] __attribute__((naked, noipa))
void ResumeJumpContext(NativeJumpContext*, int) {
    asm volatile(
        "movl 0x4(%%esp),%%ebx\n\t"
        "movl (%%ebx),%%ebp\n\t"
        "movl 0x18(%%ebx),%%esi\n\t"
        "cmpl %%fs:0x0,%%esi\n\t"
        "je 1f\n\t"
        "pushl %%esi\n\t"
        "call %P0\n\t"
        "addl $0x4,%%esp\n"
        "1:\n\t"
        "cmpl $0x0,%%esi\n\t"
        "je 3f\n\t"
        "leal 0x20(%%ebx),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P1\n\t"
        "orl %%eax,%%eax\n\t"
        "je 2f\n\t"
        "movl 0x20(%%ebx),%%eax\n\t"
        "cmpl $0x56433230,%%eax\n\t"
        "jne 2f\n\t"
        "movl 0x24(%%ebx),%%eax\n\t"
        "orl %%eax,%%eax\n\t"
        "je 3f\n\t"
        "pushl %%ebx\n\t"
        "call *%%eax\n\t"
        "jmp 3f\n"
        "2:\n\t"
        "movl 0x1c(%%ebx),%%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%esi\n\t"
        "call %P2\n\t"
        "addl $0x8,%%esp\n"
        "3:\n\t"
        "pushl $0x0\n\t"
        "movl 0x14(%%ebx),%%eax\n\t"
        "call %P3\n\t"
        "movl %%ebx,%%edx\n\t"
        "movl 0x4(%%edx),%%ebx\n\t"
        "movl 0x8(%%edx),%%edi\n\t"
        "movl 0xc(%%edx),%%esi\n\t"
        "movl 0x8(%%esp),%%eax\n\t"
        "cmpl $0x1,%%eax\n\t"
        "adcl $0x0,%%eax\n\t"
        "movl 0x10(%%edx),%%esp\n\t"
        "addl $0x4,%%esp\n\t"
        "jmp *0x14(%%edx)"
        :: "i"(&UnwindNativeRegistrationChain), "i"(&TryReadJumpCookie),
           "i"(&UnwindNativeScopes), "i"(&NotifyNativeFrameTransfer)
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

}  // namespace nfs::platform
