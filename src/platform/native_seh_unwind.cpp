#include "core/hook.h"
#include "platform/native_exception.h"
#include "platform/native_seh_unwind.h"
#include "core/original.h"
#include "core/preserve.h"

#include <cstddef>
#include <cstdint>

// Registration and unwind routines use the OS frame, including EBP and FS:0.

namespace nfs::platform {
namespace {

#define NFS_SCOPE_COLLISION_HANDLER_SYMBOL "nfs_handle_scope_unwind_collision"

struct NativeFrameTransferNotification {
    std::uint32_t signature;
    std::uintptr_t handlerAddress;
    std::uint32_t code;
    std::uintptr_t callerFrame;
};
static_assert(sizeof(NativeFrameTransferNotification) == 16);
static_assert(offsetof(NativeFrameTransferNotification, handlerAddress) == 4);
static_assert(offsetof(NativeFrameTransferNotification, code) == 8);
static_assert(offsetof(NativeFrameTransferNotification, callerFrame) == 12);

#define NFS_FRAME_TRANSFER_NOTIFICATION "nfs_native_frame_transfer_notification"
// Debugger record shared by both frame-transfer entry points.
[[gnu::used]] constinit NativeFrameTransferNotification frameTransferNotification
    __asm__(NFS_FRAME_TRANSFER_NOTIFICATION) = {0x19930520u, 0u, 0u, 0u};

struct [[gnu::may_alias]] NativeExceptionPrefix {
    unsigned code;
    unsigned flags;
};

int HandleScopeUnwindCollision(const NativeExceptionPrefix* exception,
                               void* frame, void* context, void** dispatcher)
    __asm__(NFS_SCOPE_COLLISION_HANDLER_SYMBOL);

__attribute__((used, noipa))
int HandleScopeUnwindCollision(const NativeExceptionPrefix* exception,
                               void* frame, void*, void** dispatcher) {
    if ((exception->flags & 6u) == 0) {
        return 1;
    }
    *dispatcher = frame;
    return 3;
}

}  // namespace

// RtlUnwind resumes at the instruction after the call with this frame intact.
__attribute__((naked)) void UnwindNativeRegistrationChain(void* /*registration*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "pushl %ebp\n\t"
        "pushl $0x0\n\t"
        "pushl $0x0\n\t"
        "pushl $" ".Lresume_native_unwind\n\t"
        "pushl 0x8(%ebp)\n\t"
        "movl $" NFS_UNWIND_NATIVE_FRAMES_SYMBOL ",%eax\n\t"  // 0x0085D380
        "call *%eax\n"
        ".Lresume_native_unwind:\n\t"
        "popl %ebp\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret");
}

// 0x007C514A, 104 bytes. _local_unwind2(registration, stop): registers a
// guard record on the stack (handler 0x007C5128, level -2, the
// registration), then walks the registration's scope table (+8) from its
// current level (+0xC) towards `stop` or -1. For each level it stores the
// enclosing level into both the guard record and the registration.
// When the level has no filter (a __finally), it pushes the 0x101 word
// and invokes the debugger notification with the handler address in eax.
// The helper reads the code from the parent frame. The walker calls the handler
// with the caller's ebp -- the parent's frame, which is why the callers
// set ebp before they come here. Unhooks the guard record and returns.
// The notification preserves ecx, so the finally funclet receives the
// enclosing level that the original loaded at 0x007C517F. Keep the direct
// call: using ecx as the notification target would replace that input.
// cdecl, two words, bare `ret`.
NFS_TAKES_EBP_CDECL
__attribute__((naked)) void UnwindNativeScopes(void* /*registration*/, int /*stop*/) {
    __asm__ volatile(
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "movl 0x10(%esp),%eax\n\t"
        "pushl %eax\n\t"
        "pushl $0xfffffffe\n\t"
        "pushl $" NFS_SCOPE_COLLISION_HANDLER_SYMBOL "\n\t"  // 0x007C5128
        "pushl %fs:0x0\n\t"
        "movl %esp,%fs:0x0\n"
        "1:\n\t"
        "movl 0x20(%esp),%eax\n\t"
        "movl 0x8(%eax),%ebx\n\t"
        "movl 0xc(%eax),%esi\n\t"
        "cmpl $0xffffffff,%esi\n\t"
        "je 3f\n\t"
        "cmpl 0x24(%esp),%esi\n\t"
        "je 3f\n\t"
        "leal (%esi,%esi,2),%esi\n\t"
        "movl (%ebx,%esi,4),%ecx\n\t"
        "movl %ecx,0x8(%esp)\n\t"
        "movl %ecx,0xc(%eax)\n\t"
        "cmpl $0x0,0x4(%ebx,%esi,4)\n\t"
        "jne 2f\n\t"
        "pushl $0x101\n\t"
        "movl 0x8(%ebx,%esi,4),%eax\n\t"
        "call " NFS_NOTIFY_FRAME_SYMBOL "\n\t"  // Preserve enclosing level in ECX.
        "call *0x8(%ebx,%esi,4)\n"
        "2:\n\t"
        "jmp 1b\n"
        "3:\n\t"
        "popl %fs:0x0\n\t"
        "addl $0xc,%esp\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "ret");
}

// 0x007C51B2, 35 bytes. _abnormal_termination: 1 when the innermost fs:0
// record is a _local_unwind2 guard (handler 0x007C5128) whose level (+8)
// equals the current level of the registration it guards (+0xC, then its
// +0xC) -- that is, a __finally entered by an unwind -- else 0. Reads
// fs:0, hence naked. cdecl, no words, bare `ret`.
__attribute__((naked)) int IsNativeScopeUnwinding() {
    __asm__ volatile(
        "xorl %eax,%eax\n\t"
        "movl %fs:0x0,%ecx\n\t"
        "cmpl $" NFS_SCOPE_COLLISION_HANDLER_SYMBOL ",0x4(%ecx)\n\t"  // 0x007C5128
        "jne 1f\n\t"
        "movl 0xc(%ecx),%edx\n\t"
        "movl 0xc(%edx),%edx\n\t"
        "cmpl %edx,0x8(%ecx)\n\t"
        "jne 1f\n\t"
        "movl $0x1,%eax\n"
        "1:\n\t"
        "ret");
}

// This variant receives the notification code in ECX. It joins the same
// stores without losing the caller-owned return address or registers.
NFS_TAKES_EAX_ECX_EBP_STDCALL __attribute__((naked)) void NFS_STDCALL
NotifyNativeFrameTransferWithRegisterCode(int /*unused*/) {
    __asm__ volatile(
        "pushl %ebx\n\t"
        "pushl %ecx\n\t"
        "movl $" NFS_FRAME_TRANSFER_NOTIFICATION ",%ebx\n\t"
        "pushl $" ".Lstore_native_frame_transfer\n\t"
        "ret");
}

// 0x007C51DE, 24 bytes. _NLG_Notify: stores the code -- read from the
// caller's frame at [ebp+8], not from its own stack word --, the handler
// address from eax and the caller's ebp into the notification block
// (+8, +4, +0xC), originally at 0x00906280 for the debugger. ebx and ecx
// are restored. Argument in eax, frame through ebp: naked. stdcall, one
// word, `ret 0x4`.
NFS_TAKES_EAX_EBP_STDCALL __attribute__((naked)) void NFS_STDCALL
NotifyNativeFrameTransfer(int /*code*/) {
    __asm__ volatile(
        "pushl %ebx\n\t"
        "pushl %ecx\n\t"
        "movl $" NFS_FRAME_TRANSFER_NOTIFICATION ",%ebx\n\t"
        "movl 0x8(%ebp),%ecx\n\t"
        ".Lstore_native_frame_transfer:\n\t"
        "movl %ecx,0x8(%ebx)\n\t"
        "movl %eax,0x4(%ebx)\n\t"
        "movl %ebp,0xc(%ebx)\n\t"
        "popl %ecx\n\t"
        "popl %ebx\n\t"
        "ret $0x4");
}

#undef NFS_FRAME_TRANSFER_NOTIFICATION

}  // namespace nfs::platform

NFS_DIAGNOSTIC_CODE(0x007c5108, nfs::platform::UnwindNativeRegistrationChain);
NFS_DIAGNOSTIC_CODE(0x007c514a, nfs::platform::UnwindNativeScopes);
NFS_DIAGNOSTIC_CODE(0x007c51de, nfs::platform::NotifyNativeFrameTransfer);
