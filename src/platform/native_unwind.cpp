#include "platform/native_frame_unwind.h"
#include "game/runtime/security_cookie_storage.h"
#include "platform/imports.h"
#include "platform/native_seh_unwind.h"
#include "platform/native_exception.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/runtime/exceptions/exception_frame_dispatch.h"
#include "game/runtime/thread_exception_handlers.h"
#include "core/original_data/shared/objects.h"

#define NFS_HANDLE_CXX_CATCH_GUARD_SYMBOL "nfs_handle_cxx_catch_guard"
#define NFS_INVOKE_NATIVE_FRAME_FUNCLET_SYMBOL "nfs_invoke_native_frame_funclet"
#define NFS_CXX_FRAME_STATE_SCOPE_SYMBOL "nfs_cxx_frame_state_scope"
#define NFS_CXX_FRAME_STATE_FINALLY_SYMBOL "nfs_cxx_frame_state_finally"
#define NFS_CXX_FRAME_STATE_FILTER_SYMBOL "nfs_cxx_frame_state_filter"
#define NFS_CXX_FRAME_STATE_HANDLER_SYMBOL "nfs_cxx_frame_state_handler"

namespace nfs::platform {
namespace {
// The five-word catch invocation links these six words at EBP - 0x18.
struct __attribute__((may_alias)) NativeCatchGuardRecord {
    void* previous;
    void* handler;
    unsigned cookie;
    void* metadata;
    void* establisher;
    int depth;
};

struct __attribute__((may_alias)) NativeExceptionRecordPrefix {
    unsigned code;
    unsigned flags;
};

static_assert(sizeof(NativeCatchGuardRecord) == 0x18);
static_assert(offsetof(NativeCatchGuardRecord, cookie) == 0x8);
static_assert(offsetof(NativeCatchGuardRecord, metadata) == 0xc);
static_assert(offsetof(NativeCatchGuardRecord, establisher) == 0x10);
static_assert(offsetof(NativeCatchGuardRecord, depth) == 0x14);
static_assert(offsetof(NativeExceptionRecordPrefix, flags) == 0x4);
}  // namespace

// These entries run with the registered frame's EBP. The two scope rows
// reproduce the __finally and filtered handler of 0x008BCB78.
extern "C" void CxxFrameStateFinally() __asm__(NFS_CXX_FRAME_STATE_FINALLY_SYMBOL);
extern "C" int CxxFrameStateFilter() __asm__(NFS_CXX_FRAME_STATE_FILTER_SYMBOL);
extern "C" void CxxFrameStateHandler() __asm__(NFS_CXX_FRAME_STATE_HANDLER_SYMBOL);

extern "C" __attribute__((used)) constinit const NativeScopeTableEntry cxxFrameStateScopes[2]
    __asm__(NFS_CXX_FRAME_STATE_SCOPE_SYMBOL) = {
        {0xffffffffu, nullptr, &CxxFrameStateFinally},
        {0, &CxxFrameStateFilter, &CxxFrameStateHandler},
    };

static void* NFS_STDCALL InvokeNativeFrameFunclet(void*, void*, int)
    __asm__(NFS_INVOKE_NATIVE_FRAME_FUNCLET_SYMBOL);

void* CallGuardedCxxCatch(void*, void*, void*, int, int)
    __asm__(NFS_CALL_GUARDED_CXX_CATCH_SYMBOL);
int HandleCxxCatchGuard(void*, void*, void*, void*)
    __asm__(NFS_HANDLE_CXX_CATCH_GUARD_SYMBOL);

// RaiseException stays behind the existing native import slot. Its stdcall
// target sees exactly four words and cleans them before returning, if it can.
__attribute__((naked, noipa)) unsigned NFS_STDCALL RaiseNativeException(
    unsigned /*code*/, unsigned /*flags*/, unsigned /*count*/,
    const void* /*arguments*/) {
    asm volatile("jmp *" NFS_ASM_IMPORT(RaiseException));
}

// The unwinder can resume at the supplied continuation instead of returning.
// The import must see the caller's return address and four original words.
// The slot resolves to RtlUnwind on Windows and the unsupported-service trap on Linux.
__attribute__((naked, noipa)) void NFS_STDCALL UnwindNativeFrames(
    [[maybe_unused]] void* targetFrame, [[maybe_unused]] void* continuation,
    [[maybe_unused]] void* exception, [[maybe_unused]] void* returnValue) {
    asm volatile("jmp *" NFS_ASM_IMPORT(RtlUnwind));
}

// 0x007C4CD0, 60 bytes. __CxxFrameHandler(exception, registration,
// context, dispatcher) with the function's FuncInfo in eax: clears the
// direction flag and hands all five to 0x007CF6F0 with no marker, catch
// depth 0 and the recursive flag 0; its answer is the answer. The
// FuncInfo arrives in eax from the per-function thunks, which no C++
// declaration can receive, hence naked: the original's instructions one
// for one, compared with its listing line by line. The call goes through
// eax, which is pushed before. cdecl, four words, bare `ret`.
NFS_TAKES_EAX_CDECL __attribute__((naked)) int EnterCxxExceptionFrame(
    void* /*exception*/, void* /*registration*/, void* /*context*/,
    void* /*dispatcher*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "subl $0x8,%esp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "cld\n\t"
        "movl %eax,-0x8(%ebp)\n\t"
        "pushl $0x0\n\t"
        "pushl $0x0\n\t"
        "pushl $0x0\n\t"
        "movl -0x8(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "movl 0x14(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl 0x10(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "movl 0x8(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl $" NFS_DISPATCH_CXX_FRAME_SYMBOL ",%eax\n\t"  // 0x007CF6F0
        "call *%eax\n\t"
        "addl $0x20,%esp\n\t"
        "movl %eax,-0x4(%ebp)\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl -0x4(%ebp),%eax\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret");
}

// 0x007C4D40, 103 bytes. _CallCatchBlock2(registration, FuncInfo,
// handler, catch depth, NLG code): builds a guard record in its frame at
// ebp-0x18 -- next, the guard handler 0x007C4DB0, the cookie read from
// 0x00906980, the FuncInfo, the registration, the catch depth plus one
// -- links it into fs:0, calls _CallSettingFrame (0x007D09D0, stdcall,
// three words: the handler, the registration, the code), unlinks the
// record and answers the continuation address the catch block returned.
// A record on the stack whose address goes into fs:0 at a fixed place of
// the frame: naked, the original's instructions one for one, compared
// with its listing line by line. The call goes through eax, pushed
// before. cdecl, five words, bare `ret`.
__attribute__((naked)) void* CallGuardedCxxCatch(
    void* /*registration*/, void* /*info*/, void* /*handler*/,
    int /*depth*/, int /*code*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "subl $0x1c,%esp\n\t"
        "movl $0x0,-0x18(%ebp)\n\t"
        "movl $" NFS_HANDLE_CXX_CATCH_GUARD_SYMBOL ",-0x14(%ebp)\n\t"  // 0x007C4DB0
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%eax\n\t"
        "movl %eax,-0x10(%ebp)\n\t"
        "movl 0xc(%ebp),%ecx\n\t"
        "movl %ecx,-0xc(%ebp)\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "movl %edx,-0x8(%ebp)\n\t"
        "movl 0x14(%ebp),%eax\n\t"
        "addl $0x1,%eax\n\t"
        "movl %eax,-0x4(%ebp)\n\t"
        "movl %fs:0x0,%eax\n\t"
        "movl %eax,-0x18(%ebp)\n\t"
        "leal -0x18(%ebp),%eax\n\t"
        "movl %eax,%fs:0x0\n\t"
        "movl 0x18(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl 0x10(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "movl $" NFS_INVOKE_NATIVE_FRAME_FUNCLET_SYMBOL ",%eax\n\t"  // 0x007D09D0
        "call *%eax\n\t"
        "movl %eax,-0x1c(%ebp)\n\t"
        "movl -0x18(%ebp),%eax\n\t"
        "movl %eax,%fs:0x0\n\t"
        "movl -0x1c(%ebp),%eax\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret");
}

// The operating system calls this after dispatching into the guard that
// CallGuardedCxxCatch linked. The guard stores its own catch depth.
int HandleCxxCatchGuard(void* exception, void* guard, void* context,
                        void* /*dispatcher*/) {
    asm volatile("cld" ::: "memory");
    const auto& record = *static_cast<const volatile NativeCatchGuardRecord*>(guard);
    if (record.cookie != ::nfs::runtime::SecurityCookieWord()) {
        constexpr unsigned invalidStack = 0x8u;
        constexpr int continueSearch = 1;
        auto& flags = static_cast<NativeExceptionRecordPrefix*>(exception)->flags;
        flags |= invalidStack;
        return continueSearch;
    }
    const int depth = record.depth;
    void* const info = record.metadata;
    void* const registration = record.establisher;
    return runtime::DispatchCxxFrame(exception, registration, context, nullptr,
                                     info, depth, guard, 0);
}

// 0x007D09D0, 76 bytes. _CallSettingFrame(funclet, registration, code):
// ebp becomes the parent's frame (registration + 0xC) while the old one
// is kept on the stack; the notification _NLG_Notify1 (0x007C51D5, the
// funclet in eax, the code in ecx and on the stack) is posted; the
// funclet is called with esi and edi saved around it; ebp comes back, the
// code (2 when it was 0x100) is posted again with the funclet's answer
// in eax, and that answer -- a catch block's continuation address -- is
// the answer. The frame swap and the register inputs of the notification
// have no C++ form: naked, the original's instructions one for one,
// compared with its listing line by line. No register is free at the
// first notification (eax and ecx are its inputs, ebx and ebp are set,
// edx may reach the funclet), so it is called through a literal after
// the body; at the second one edx is free (nothing here reads it again,
// and it is scratch to the caller). stdcall, three words, `ret 0xc`.
NFS_TAKES_EAX_ECX_EBP_STDCALL __attribute__((naked, used, noipa)) static void* NFS_STDCALL
InvokeNativeFrameFunclet(void* /*funclet*/, void* /*registration*/,
                        int /*code*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "subl $0x4,%esp\n\t"
        "pushl %ebx\n\t"
        "pushl %ecx\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "addl $0xc,%eax\n\t"
        "movl %eax,-0x4(%ebp)\n\t"
        "movl 0x8(%ebp),%eax\n\t"
        "pushl %ebp\n\t"
        "pushl 0x10(%ebp)\n\t"
        "movl 0x10(%ebp),%ecx\n\t"
        "movl -0x4(%ebp),%ebp\n\t"
        "call *9f\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "call *%eax\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "movl %ebp,%ebx\n\t"
        "popl %ebp\n\t"
        "movl 0x10(%ebp),%ecx\n\t"
        "pushl %ebp\n\t"
        "movl %ebx,%ebp\n\t"
        "cmpl $0x100,%ecx\n\t"
        "jne 1f\n\t"
        "movl $0x2,%ecx\n"
        "1:\n\t"
        "pushl %ecx\n\t"
        "movl $" NFS_NOTIFY_FRAME_REGISTER_CODE_SYMBOL ",%edx\n\t"  // 0x007C51D5
        "call *%edx\n\t"
        "popl %ebp\n\t"
        "popl %ecx\n\t"
        "popl %ebx\n\t"
        "leave\n\t"
        "ret $0xc\n"
        "9:\n\t"
        ".long " NFS_NOTIFY_FRAME_REGISTER_CODE_SYMBOL);  // 0x007C51D5
}

// 0x007CFC60, 248 bytes, with its __finally piece 0x007CFD58 (41 bytes)
// and the code after it 0x007CFD81 (41 bytes), which the database keeps
// apart. __FrameUnwindToState(registration, dispatcher, FuncInfo, target
// state): scope table 0x008BCB78 -- level 0 a __finally (0x007CFD58),
// level 1 filtered by 0x007CFD28 (the filter below) with the handler
// 0x007CFD35. Counts one more unwind in progress in the per-thread data
// (0x007CD100, +0x84), then walks from the registration's state (+8)
// down to the target: a state out of the unwind map's range (FuncInfo
// +4) is _inconsistency (0x007D0AB0); each state's entry (FuncInfo +8,
// eight bytes each) gives the next state and an action, which is called
// through _CallSettingFrame (0x007D09D0, code 0x103) after the
// registration's state is set to the next one. At the end the __finally
// counts the unwind done (only while the count is positive), a state
// other than the target is _inconsistency, and the registration's state
// becomes the reached one, which is also left in eax. cdecl, four words,
// bare `ret`.
__attribute__((naked)) void UnwindCxxFrameToState(
    void* /*registration*/, void* /*dispatcher*/, const void* /*metadata*/,
    int /*state*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "pushl $0xffffffff\n\t"
        "pushl $" NFS_CXX_FRAME_STATE_SCOPE_SYMBOL "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"  // 0x007CD5E4
        "movl %fs:0x0,%eax\n\t"
        "pushl %eax\n\t"
        "movl %esp,%fs:0x0\n\t"
        "addl $0xffffffe8,%esp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "movl %esp,-0x18(%ebp)\n\t"
        "movl 0x8(%ebp),%eax\n\t"
        "movl 0x8(%eax),%ecx\n\t"
        "movl %ecx,-0x1c(%ebp)\n\t"
        "leal -0x24(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "movl $" NFS_ENTER_NATIVE_CXX_UNWIND_SYMBOL ",%eax\n\t"
        "call *%eax\n\t"
        "addl $0x4,%esp\n\t"
        "movl $0x0,-0x4(%ebp)\n"
        "1:\n\t"
        "movl -0x1c(%ebp),%edx\n\t"
        "cmpl 0x14(%ebp),%edx\n\t"
        "je 6f\n\t"
        "cmpl $0xffffffff,-0x1c(%ebp)\n\t"
        "jle 2f\n\t"
        "movl 0x10(%ebp),%eax\n\t"
        "movl -0x1c(%ebp),%ecx\n\t"
        "cmpl 0x4(%eax),%ecx\n\t"
        "jge 2f\n\t"
        "jmp 3f\n"
        "2:\n\t"
        "movl $" NFS_CXX_UNWIND_INCONSISTENCY_SYMBOL ",%eax\n\t"  // 0x007D0AB0
        "call *%eax\n"
        "3:\n\t"
        "movl 0x10(%ebp),%edx\n\t"
        "movl 0x8(%edx),%eax\n\t"
        "movl -0x1c(%ebp),%ecx\n\t"
        "movl (%eax,%ecx,8),%edx\n\t"
        "movl %edx,-0x20(%ebp)\n\t"
        "movl $0x1,-0x4(%ebp)\n\t"
        "movl 0x10(%ebp),%eax\n\t"
        "movl 0x8(%eax),%ecx\n\t"
        "movl -0x1c(%ebp),%edx\n\t"
        "cmpl $0x0,0x4(%ecx,%edx,8)\n\t"
        "je 4f\n\t"
        "movl 0x8(%ebp),%eax\n\t"
        "movl -0x20(%ebp),%ecx\n\t"
        "movl %ecx,0x8(%eax)\n\t"
        "pushl $0x103\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl 0x10(%ebp),%eax\n\t"
        "movl 0x8(%eax),%ecx\n\t"
        "movl -0x1c(%ebp),%edx\n\t"
        "movl 0x4(%ecx,%edx,8),%eax\n\t"
        "pushl %eax\n\t"
        "movl $" NFS_INVOKE_NATIVE_FRAME_FUNCLET_SYMBOL ",%eax\n\t"  // 0x007D09D0
        "call *%eax\n"
        "4:\n\t"
        "movl $0x0,-0x4(%ebp)\n\t"
        "jmp 5f\n\t"
        ".globl " NFS_CXX_FRAME_STATE_FILTER_SYMBOL "\n"
        NFS_CXX_FRAME_STATE_FILTER_SYMBOL ":\n\t"  // 0x007CFD28
        "movl -0x14(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl $" NFS_REJECT_CXX_UNWIND_FAULT_SYMBOL ",%eax\n\t"  // 0x007CFDB0
        "call *%eax\n\t"
        "addl $0x4,%esp\n\t"
        "ret\n\t"
        ".globl " NFS_CXX_FRAME_STATE_HANDLER_SYMBOL "\n"
        NFS_CXX_FRAME_STATE_HANDLER_SYMBOL ":\n\t"  // 0x007CFD35
        "movl -0x18(%ebp),%esp\n\t"
        "movl $0x0,-0x4(%ebp)\n"
        "5:\n\t"
        "movl -0x20(%ebp),%edx\n\t"
        "movl %edx,-0x1c(%ebp)\n\t"
        "jmp 1b\n"
        "6:\n\t"
        "movl $0xffffffff,-0x4(%ebp)\n\t"
        "call 7f\n\t"
        "jmp 9f\n"
        // 0x007CFD58: the __finally piece, called on the normal path.
        "7:\n\t"
        ".globl " NFS_CXX_FRAME_STATE_FINALLY_SYMBOL "\n"
        NFS_CXX_FRAME_STATE_FINALLY_SYMBOL ":\n\t"  // 0x007CFD58
        "leal -0x28(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "movl $" NFS_LEAVE_NATIVE_CXX_UNWIND_SYMBOL ",%eax\n\t"
        "call *%eax\n\t"
        "addl $0x4,%esp\n\t"
        "ret\n"
        // 0x007CFD81: after the __finally.
        "9:\n\t"
        "movl -0x1c(%ebp),%eax\n\t"
        "cmpl 0x14(%ebp),%eax\n\t"
        "jne 10f\n\t"
        "jmp 11f\n"
        "10:\n\t"
        "movl $" NFS_CXX_UNWIND_INCONSISTENCY_SYMBOL ",%eax\n\t"  // 0x007D0AB0
        "call *%eax\n"
        "11:\n\t"
        "movl 0x8(%ebp),%ecx\n\t"
        "movl -0x1c(%ebp),%edx\n\t"
        "movl %edx,0x8(%ecx)\n\t"
        "movl -0x10(%ebp),%ecx\n\t"
        "movl %ecx,%fs:0x0\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret");
}

}  // namespace nfs::platform

NFS_DIAGNOSTIC_CODE(0x007c4d40, nfs::platform::CallGuardedCxxCatch);
NFS_DIAGNOSTIC_CODE(0x007c4db0, nfs::platform::HandleCxxCatchGuard);
NFS_DIAGNOSTIC_CODE(0x007d09d0, nfs::platform::InvokeNativeFrameFunclet);

NFS_DIAGNOSTIC_CODE(0x007cfc60, nfs::platform::UnwindCxxFrameToState);
