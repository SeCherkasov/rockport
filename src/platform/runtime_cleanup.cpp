#include "platform/runtime_cleanup.h"
#include "platform/native_seh_unwind.h"
#include "platform/native_frame_unwind.h"
#include "core/original.h"

#include <cstring>

extern "C" void nfs_runtime_cleanup_funclet() __asm__("nfs_runtime_cleanup_funclet");
namespace {
struct CleanupScope {
    int enclosing;
    void* filter;
    void (*cleanup)();
};
}
extern "C" const CleanupScope nfs_runtime_cleanup_scope
    __asm__("nfs_runtime_cleanup_scope") = {-1, nullptr, nfs_runtime_cleanup_funclet};

// Native unwinding enters with the parent's EBP, not a C++ call frame.
// Only this boundary depends on that convention; file operations use C++.
extern "C" __attribute__((naked, used, noipa)) void nfs_runtime_cleanup_funclet() {
    __asm__ volatile(
        "pushl %ebx\n\t"
        "movl %esp,%ebx\n\t"
        "andl $-16,%esp\n\t"
        "subl $12,%esp\n\t"
        "pushl 16(%ebp)\n\t"
        "call *12(%ebp)\n\t"
        "movl %ebx,%esp\n\t"
        "popl %ebx\n\t"
        "ret");
}

namespace nfs::platform {
int HandleNativeCleanupFrame(const void* exception, void* registration,
                             void* dispatcher, const NativeCleanupPlan& plan) {
    // 0x007C4CD0 cleared DF before dispatch. With no try blocks,
    // 0x007CF6F0 enters the walker only during unwind. Keep that walker
    // for its thread counter, funclet notifications and termination policy.
    asm volatile("cld" ::: "memory");
    using Flags = unsigned __attribute__((may_alias, aligned(1)));
    const auto* const field = static_cast<const unsigned char*>(exception) + 4;
    const unsigned flags = *reinterpret_cast<const volatile Flags*>(field);
    if ((flags & 0x66u) != 0 && plan.stateCount != 0) {
        UnwindCxxFrameToState(registration, dispatcher, &plan, -1);
    }
    constexpr int continueSearch = 1;
    return continueSearch;
}

__attribute__((naked, noipa)) void RunWithRuntimeCleanup(
    void (*)(void*), void (*)(void*), void*) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "pushl $-1\n\t"
        "pushl $nfs_runtime_cleanup_scope\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %fs:0,%eax\n\t"
        "pushl %eax\n\t"
        "movl %esp,%fs:0\n\t"
        "subl $16,%esp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "andl $-16,%esp\n\t"
        "subl $12,%esp\n\t"
        "pushl 16(%ebp)\n\t"
        "movl $0,-4(%ebp)\n\t"
        "call *8(%ebp)\n\t"
        "movl $-1,-4(%ebp)\n\t"
        "call nfs_runtime_cleanup_funclet\n\t"
        "leal -44(%ebp),%esp\n\t"
        "movl -16(%ebp),%eax\n\t"
        "movl %eax,%fs:0\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret");
}
}

extern "C" void nfs_runtime_filter_funclet() __asm__("nfs_runtime_filter_funclet");
extern "C" void nfs_runtime_filter_handler() __asm__("nfs_runtime_filter_handler");
namespace {
struct ExceptionFilterScope {
    int enclosing;
    void (*filter)();
    void (*handler)();
};
}
extern "C" const ExceptionFilterScope nfs_runtime_filter_scope
    __asm__("nfs_runtime_filter_scope") = {
        -1, nfs_runtime_filter_funclet, nfs_runtime_filter_handler};

// HandleNativeScopeFrame enters both adapters with the registered parent's EBP.
// Its dispatch path publishes EXCEPTION_POINTERS at registration - 4.
extern "C" __attribute__((naked, used, noipa)) void nfs_runtime_filter_funclet() {
    __asm__ volatile(
        "pushl %ebx\n\t"
        "movl %esp,%ebx\n\t"
        "andl $-16,%esp\n\t"
        "subl $8,%esp\n\t"
        "pushl 16(%ebp)\n\t"
        "pushl -20(%ebp)\n\t"
        "call *12(%ebp)\n\t"
        "movl %ebx,%esp\n\t"
        "popl %ebx\n\t"
        "ret");
}

extern "C" __attribute__((naked, used, noipa)) void nfs_runtime_filter_handler() {
    __asm__ volatile(
        "movl -24(%ebp),%esp\n\t"
        "movl $-1,-4(%ebp)\n\t"
        "jmp .Lnfs_runtime_filter_exit");
}

namespace nfs::platform {
unsigned RuntimeExceptionCode(const void* exceptionPointers) {
    // The first word of EXCEPTION_POINTERS points at EXCEPTION_RECORD,
    // whose first word is ExceptionCode, on both native x86 layouts.
    const void* record;
    std::memcpy(&record, exceptionPointers, sizeof(record));
    unsigned code;
    std::memcpy(&code, record, sizeof(code));
    return code;
}

__attribute__((naked, noipa)) void RunWithRuntimeExceptionFilter(
    void (*)(void*), int (*)(void*, void*), void*) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "pushl $-1\n\t"
        "pushl $nfs_runtime_filter_scope\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %fs:0,%eax\n\t"
        "pushl %eax\n\t"
        "movl %esp,%fs:0\n\t"
        "subl $16,%esp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "movl %esp,-24(%ebp)\n\t"
        "andl $-16,%esp\n\t"
        "subl $12,%esp\n\t"
        "pushl 16(%ebp)\n\t"
        "movl $0,-4(%ebp)\n\t"
        "call *8(%ebp)\n\t"
        "movl $-1,-4(%ebp)\n\t"
        "movl -24(%ebp),%esp\n"
        ".Lnfs_runtime_filter_exit:\n\t"
        "movl -16(%ebp),%eax\n\t"
        "movl %eax,%fs:0\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret");
}

void RunWithRuntimeExceptionFilter(void (*operation)(void*),
                                   int (*filter)(void*), void* payload) {
    struct Invocation {
        void (*operation)(void*);
        int (*filter)(void*);
        void* payload;
    } invocation{operation, filter, payload};
    RunWithRuntimeExceptionFilter([](void* state) {
        auto& call = *static_cast<Invocation*>(state);
        call.operation(call.payload);
    }, [](void* exceptionPointers, void* state) {
        return static_cast<Invocation*>(state)->filter(exceptionPointers);
    }, &invocation);
}
}
