#include "platform/native_catch_frame.h"
#include "platform/native_exception.h"
#include "platform/native_seh_unwind.h"
#include "platform/native_frame_unwind.h"

#include "game/runtime/thread_exception_handlers.h"
#include "game/runtime/thread_record.h"
#include "game/runtime/exceptions/cxx_exception_record.h"
#include "game/runtime/exceptions/exception_catch_dispatch.h"

#define NFS_INVOKE_CXX_EXCEPTION_DESTRUCTOR_SYMBOL "nfs_invoke_cxx_exception_destructor"

#define NFS_CXX_CATCH_SCOPE_SYMBOL "nfs_cxx_catch_scope"
#define NFS_CXX_CATCH_FINALLY_SYMBOL "nfs_cxx_catch_finally"
#define NFS_CXX_CATCH_RETHROW_FILTER_SYMBOL "nfs_cxx_catch_rethrow_filter"
#define NFS_CXX_CATCH_RETHROW_HANDLER_SYMBOL "nfs_cxx_catch_rethrow_handler"
#define NFS_CXX_DESTROY_SCOPE_SYMBOL "nfs_cxx_destroy_scope"
#define NFS_CXX_DESTROY_FAULT_FILTER_SYMBOL "nfs_cxx_destroy_fault_filter"
#define NFS_CXX_DESTROY_FAULT_HANDLER_SYMBOL "nfs_cxx_destroy_fault_handler"

namespace nfs::platform {

extern "C" void CxxCatchFinally() __asm__(NFS_CXX_CATCH_FINALLY_SYMBOL);
extern "C" int CxxCatchRethrowFilter() __asm__(NFS_CXX_CATCH_RETHROW_FILTER_SYMBOL);
extern "C" void CxxCatchRethrowHandler() __asm__(NFS_CXX_CATCH_RETHROW_HANDLER_SYMBOL);
extern "C" int CxxDestroyFaultFilter() __asm__(NFS_CXX_DESTROY_FAULT_FILTER_SYMBOL);
extern "C" void CxxDestroyFaultHandler() __asm__(NFS_CXX_DESTROY_FAULT_HANDLER_SYMBOL);

extern "C" __attribute__((used)) constinit const NativeScopeTableEntry cxxCatchScopes[2]
    __asm__(NFS_CXX_CATCH_SCOPE_SYMBOL) = {
        {0xffffffffu, nullptr, &CxxCatchFinally},
        {0, &CxxCatchRethrowFilter, &CxxCatchRethrowHandler},
    };

extern "C" __attribute__((used)) constinit const NativeScopeTableEntry cxxDestroyScope
    __asm__(NFS_CXX_DESTROY_SCOPE_SYMBOL) = {
        0xffffffffu, &CxxDestroyFaultFilter, &CxxDestroyFaultHandler,
    };

// The OS scope tables below enter filters and handlers with their parent's
// EBP. Retain the physical slots and labels that those pieces share.
// 0x007C4C00, 50 bytes. _JumpToContinuation(address, registration):
// unhooks the innermost fs:0 record, then takes esp from the parent's
// saved esp slot just below the registration ([registration-4]) and ebp
// = registration + 0xC (kept in its own [ebp-4]: a C++ EH registration
// sits 0xC below the parent's frame pointer), and jumps to the address.
// The epilogue after the jump (0x007C4C2B..0x007C4C2F) is never reached;
// it is kept because the original has it. No calls. stdcall, two words,
// `ret 0x8` (unreached).
__attribute__((naked)) void NFS_STDCALL
ResumeCxxCatchContinuation(void* /*address*/, void* /*registration*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "pushl %ecx\n\t"
        "pushl %ebx\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "addl $0xc,%eax\n\t"
        "movl %eax,-0x4(%ebp)\n\t"
        "movl %fs:0x0,%ebx\n\t"
        "movl (%ebx),%eax\n\t"
        "movl %eax,%fs:0x0\n\t"
        "movl 0x8(%ebp),%eax\n\t"
        "movl 0xc(%ebp),%ebx\n\t"
        "movl -0x4(%ebx),%esp\n\t"
        "movl -0x4(%ebp),%ebp\n\t"
        "jmp *%eax\n\t"
        "popl %ebx\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret $0x8");
}

// 0x007C4C40, 0x007C4C50 and 0x007C4C60, 7 bytes each, the same four
// instructions: _CallMemberFunction0/1/2. The caller pushes the member's
// further words, the member's address and the object, and calls: the
// trampoline pops its return address and the object (into ecx), puts the
// return address where the member's address was, and jumps to the
// member, which returns straight to the caller taking its own words
// with it. The destructor call of DestructExceptionObject (0x007D03D0)
// uses the first with no further word, the copy constructors of
// BuildCatchObject (0x007D0130) the second with one and the third with
// two. The three entry signatures describe the original two-, three- and
// four-word stdcall callers. The member returns directly to those callers.
static void NFS_STDCALL InvokeCxxExceptionDestructor(void*, void*)
    __asm__(NFS_INVOKE_CXX_EXCEPTION_DESTRUCTOR_SYMBOL);

static __attribute__((naked, used, noipa)) void NFS_STDCALL
InvokeCxxExceptionDestructor(void* /*object*/, void* /*member*/) {
    __asm__ volatile(
        "popl %eax\n\t"
        "popl %ecx\n\t"
        "xchgl %eax,(%esp)\n\t"
        "jmp *%eax");
}

__attribute__((naked)) void NFS_STDCALL
InvokeCxxExceptionCopyConstructor(void* /*object*/, void* /*member*/,
                             const void* /*argument*/) {
    __asm__ volatile(
        "popl %eax\n\t"
        "popl %ecx\n\t"
        "xchgl %eax,(%esp)\n\t"
        "jmp *%eax");
}

__attribute__((naked)) void NFS_STDCALL
InvokeCxxExceptionVirtualBaseCopyConstructor(void* /*object*/, void* /*member*/,
                              const void* /*argument*/, int /*second*/) {
    __asm__ volatile(
        "popl %eax\n\t"
        "popl %ecx\n\t"
        "xchgl %eax,(%esp)\n\t"
        "jmp *%eax");
}

// 0x007C4C70, 88 bytes. _UnwindNestedFrames(registration, exception):
// keeps the current fs:0 record, calls RtlUnwind (the thunk 0x0085D380)
// up to the registration with the exception record, no return value and
// the target = the instruction right after the call, so RtlUnwind comes
// back there; clears the unwinding flag (+4 & ~2) of the record and puts
// the kept record back on top of fs:0 with the current chain linked
// under it. The original's target is the literal 0x007C4C9D, its own
// return point; here it is the local label after our call, the same
// point of the same instructions. eax carries the thunk (every register
// the call could clobber is pushed already, and eax is reloaded after).
// stdcall, two words, `ret 0x8`.
__attribute__((naked)) void NFS_STDCALL
UnwindNestedCxxFrames(void* /*registration*/, void* /*exception*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "subl $0x8,%esp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "movl %fs:0x0,%esi\n\t"
        "movl %esi,-0x4(%ebp)\n\t"
        "movl $1f,-0x8(%ebp)\n\t"
        "pushl $0x0\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "movl -0x8(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl $" NFS_UNWIND_NATIVE_FRAMES_SYMBOL ",%eax\n\t"  // 0x0085D380
        "call *%eax\n"
        "1:\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "movl 0x4(%eax),%ecx\n\t"
        "andl $0xfffffffd,%ecx\n\t"
        "movl 0xc(%ebp),%edx\n\t"
        "movl %ecx,0x4(%edx)\n\t"
        "movl %fs:0x0,%edi\n\t"
        "movl -0x4(%ebp),%ebx\n\t"
        "movl %edi,(%ebx)\n\t"
        "movl %ebx,%fs:0x0\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret $0x8");
}

// 0x007CFEB0, 385 bytes, with its __finally piece 0x007D0031 (140 bytes)
// and the epilogue 0x007D00BD (20 bytes), which the database keeps apart.
// CallCatchBlock(exception, registration, context, FuncInfo, handler,
// catch depth, flags): scope table 0x008BCB90 -- level 0 the __finally
// 0x007D0031, level 1 filtered by 0x007CFF6D (ExFilterRethrow, 0x007D00E0)
// with the handler 0x007CFF7A.
//
// Saves the registration's saved-esp slot (-4), pushes the exception
// object onto the per-thread chain (0x007C5050 with the object +0x18,
// the node in the frame at ebp-0x2C), keeps and replaces the per-thread
// current exception and context (0x007CD100, +0x7C and +0x80), and runs
// the handler through _CallCatchBlock2 (0x007C4D40); its answer is the
// continuation. A rethrow the filter accepts lands in the handler piece,
// which finds the try block around the catch depth in the try map and
// unwinds the frame to its state (0x007CFC60), continuation 0. The
// __finally restores the saved-esp slot, drops the chain node
// (0x007C50B0), restores the per-thread exception and context, and for a
// C++ exception (0xE06D7363, three parameters, magic 0x19930520 or
// 0x19930521) that was not rethrown, with a continuation, whose object
// is no longer on the chain (0x007C5080), destroys the object
// (0x007D03D0 with the abnormal-termination flag of 0x007C51B2). Answers
// the continuation. cdecl, seven words, bare `ret`.
__attribute__((naked)) void* RunCxxCatch(
    void* /*exception*/, void* /*registration*/, void* /*context*/,
    void* /*info*/, void* /*handler*/, int /*depth*/,
    unsigned /*flags*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "pushl $0xffffffff\n\t"
        "pushl $" NFS_CXX_CATCH_SCOPE_SYMBOL "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"  // 0x007CD5E4
        "movl %fs:0x0,%eax\n\t"
        "pushl %eax\n\t"
        "movl %esp,%fs:0x0\n\t"
        "addl $0xffffffc8,%esp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "movl %esp,-0x18(%ebp)\n\t"
        "movl 0x18(%ebp),%eax\n\t"
        "movl %eax,-0x30(%ebp)\n\t"
        "movl $0x0,-0x24(%ebp)\n\t"
        "movl 0xc(%ebp),%ecx\n\t"
        "movl -0x4(%ecx),%edx\n\t"
        "movl %edx,-0x20(%ebp)\n\t"
        "movl 0x8(%ebp),%eax\n\t"
        "movl 0x18(%eax),%ecx\n\t"
        "pushl %ecx\n\t"
        "leal -0x2c(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl $nfs_active_exception_chain_link,%eax\n\t"
        "call *%eax\n\t"
        "addl $0x8,%esp\n\t"
        "movl %eax,-0x1c(%ebp)\n\t"
        "movl $" NFS_CURRENT_THREAD_RECORD_SYMBOL ",%eax\n\t"  // 0x007CD100
        "call *%eax\n\t"
        "movl 0x7c(%eax),%eax\n\t"
        "movl %eax,-0x38(%ebp)\n\t"
        "movl $" NFS_CURRENT_THREAD_RECORD_SYMBOL ",%eax\n\t"  // 0x007CD100
        "call *%eax\n\t"
        "movl 0x80(%eax),%ecx\n\t"
        "movl %ecx,-0x34(%ebp)\n\t"
        "movl $" NFS_CURRENT_THREAD_RECORD_SYMBOL ",%eax\n\t"  // 0x007CD100
        "call *%eax\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "movl %edx,0x7c(%eax)\n\t"
        "movl $" NFS_CURRENT_THREAD_RECORD_SYMBOL ",%eax\n\t"  // 0x007CD100
        "call *%eax\n\t"
        "movl 0x10(%ebp),%ecx\n\t"
        "movl %ecx,0x80(%eax)\n\t"
        "movl $0x0,-0x4(%ebp)\n\t"
        "movl $0x1,-0x4(%ebp)\n\t"
        "movl 0x20(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl 0x1c(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "movl 0x18(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl 0x14(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "movl $" NFS_CALL_GUARDED_CXX_CATCH_SYMBOL ",%eax\n\t"  // 0x007C4D40
        "call *%eax\n\t"
        "addl $0x14,%esp\n\t"
        "movl %eax,-0x30(%ebp)\n\t"
        "movl $0x0,-0x4(%ebp)\n\t"
        "jmp 6f\n\t"
        ".globl " NFS_CXX_CATCH_RETHROW_FILTER_SYMBOL "\n"
        NFS_CXX_CATCH_RETHROW_FILTER_SYMBOL ":\n\t"  // 0x007CFF6D: the level-1 filter piece.
        "movl -0x14(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl $" NFS_FILTER_CXX_RETHROW_SYMBOL ",%eax\n\t"  // 0x007D00E0
        "call *%eax\n\t"
        "addl $0x4,%esp\n\t"
        "ret\n\t"
        ".globl " NFS_CXX_CATCH_RETHROW_HANDLER_SYMBOL "\n"
        NFS_CXX_CATCH_RETHROW_HANDLER_SYMBOL ":\n\t"  // 0x007CFF7A: the level-1 handler piece.
        "movl -0x18(%ebp),%esp\n\t"
        "leal -0x48(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "pushl 0xc(%ebp)\n\t"
        "pushl 0x14(%ebp)\n\t"
        "movl $" NFS_SELECT_CXX_RETHROW_STATE_SYMBOL ",%eax\n\t"
        "call *%eax\n\t"
        "addl $0xc,%esp\n\t"
        "movl -0x44(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl 0x14(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "pushl $0x0\n\t"
        "movl 0xc(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl $" NFS_UNWIND_CXX_FRAME_TO_STATE_SYMBOL ",%eax\n\t"  // 0x007CFC60
        "call *%eax\n\t"
        "addl $0x10,%esp\n\t"
        "movl $0x0,-0x30(%ebp)\n\t"
        "movl $0x0,-0x4(%ebp)\n"
        "6:\n\t"
        "movl $0xffffffff,-0x4(%ebp)\n\t"
        "call 7f\n\t"
        "jmp 9f\n"
        // 0x007D0031: the __finally piece, called on the normal path.
        "7:\n\t"
        ".globl " NFS_CXX_CATCH_FINALLY_SYMBOL "\n"
        NFS_CXX_CATCH_FINALLY_SYMBOL ":\n\t"  // 0x007D0031
        "movl 0xc(%ebp),%edx\n\t"
        "movl -0x20(%ebp),%eax\n\t"
        "movl %eax,-0x4(%edx)\n\t"
        "movl -0x1c(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl $nfs_active_exception_chain_unlink,%eax\n\t"
        "call *%eax\n\t"
        "addl $0x4,%esp\n\t"
        "movl $" NFS_CURRENT_THREAD_RECORD_SYMBOL ",%eax\n\t"  // 0x007CD100
        "call *%eax\n\t"
        "movl -0x38(%ebp),%edx\n\t"
        "movl %edx,0x7c(%eax)\n\t"
        "movl $" NFS_CURRENT_THREAD_RECORD_SYMBOL ",%eax\n\t"  // 0x007CD100
        "call *%eax\n\t"
        "movl -0x34(%ebp),%ecx\n\t"
        "movl %ecx,0x80(%eax)\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "cmpl $0xe06d7363,(%edx)\n\t"
        "jne 8f\n\t"
        "movl 0x8(%ebp),%eax\n\t"
        "cmpl $0x3,0x10(%eax)\n\t"
        "jne 8f\n\t"
        "movl 0x8(%ebp),%ecx\n\t"
        "cmpl $0x19930520,0x14(%ecx)\n\t"
        "je 3f\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "cmpl $0x19930521,0x14(%edx)\n\t"
        "jne 8f\n"
        "3:\n\t"
        "cmpl $0x0,-0x24(%ebp)\n\t"
        "jne 8f\n\t"
        "cmpl $0x0,-0x30(%ebp)\n\t"
        "je 8f\n\t"
        "movl 0x8(%ebp),%eax\n\t"
        "movl 0x18(%eax),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl $nfs_active_exception_chain_absent,%eax\n\t"
        "call *%eax\n\t"
        "addl $0x4,%esp\n\t"
        "testl %eax,%eax\n\t"
        "je 8f\n\t"
        "movl $" NFS_IS_SCOPE_UNWINDING_SYMBOL ",%eax\n\t"  // 0x007C51B2
        "call *%eax\n\t"
        "pushl %eax\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl $" NFS_DESTROY_THROWN_CXX_EXCEPTION_SYMBOL ",%eax\n\t"  // 0x007D03D0
        "call *%eax\n\t"
        "addl $0x8,%esp\n"
        "8:\n\t"
        "ret\n"
        // 0x007D00BD: after the __finally.
        "9:\n\t"
        "movl -0x30(%ebp),%eax\n\t"
        "movl -0x10(%ebp),%ecx\n\t"
        "movl %ecx,%fs:0x0\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret");
}

// 0x007D03D0, 130 bytes. DestructExceptionObject(exception, throw not
// allowed): scope table 0x008BCBB8, one level, filter 0x007D042E (answers
// the flag as 0 or 1: with the flag set a fault in the destructor is
// handled, else it goes on), handler 0x007D0439 (terminate, 0x007D0A20).
// With an exception whose throw info (+0x1C) names a destructor (+4),
// calls it on the object (+0x18) through _CallMemberFunction0
// (0x007C4C40). cdecl, two words, bare `ret`.
__attribute__((naked)) void DestroyThrownCxxException(
    void* /*exception*/, unsigned char /*throwNotAllowed*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "pushl $0xffffffff\n\t"
        "pushl $" NFS_CXX_DESTROY_SCOPE_SYMBOL "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"  // 0x007CD5E4
        "movl %fs:0x0,%eax\n\t"
        "pushl %eax\n\t"
        "movl %esp,%fs:0x0\n\t"
        "subl $0x8,%esp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "movl %esp,-0x18(%ebp)\n\t"
        "cmpl $0x0,0x8(%ebp)\n\t"
        "je 1f\n\t"
        "movl 0x8(%ebp),%eax\n\t"
        "movl 0x1c(%eax),%ecx\n\t"
        "cmpl $0x0,0x4(%ecx)\n\t"
        "je 1f\n\t"
        "movl $0x0,-0x4(%ebp)\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "movl 0x1c(%edx),%eax\n\t"
        "movl 0x4(%eax),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "movl 0x18(%edx),%eax\n\t"
        "pushl %eax\n\t"
        "movl $" NFS_INVOKE_CXX_EXCEPTION_DESTRUCTOR_SYMBOL ",%eax\n\t"  // 0x007C4C40
        "call *%eax\n\t"
        "movl $0xffffffff,-0x4(%ebp)\n\t"
        "jmp 1f\n\t"
        ".globl " NFS_CXX_DESTROY_FAULT_FILTER_SYMBOL "\n"
        NFS_CXX_DESTROY_FAULT_FILTER_SYMBOL ":\n\t"  // 0x007D042E: the filter piece.
        "movzbl 0xc(%ebp),%eax\n\t"
        "negl %eax\n\t"
        "sbbl %eax,%eax\n\t"
        "negl %eax\n\t"
        "ret\n\t"
        ".globl " NFS_CXX_DESTROY_FAULT_HANDLER_SYMBOL "\n"
        NFS_CXX_DESTROY_FAULT_HANDLER_SYMBOL ":\n\t"  // 0x007D0439: the handler piece.
        "movl -0x18(%ebp),%esp\n\t"
        "movl $" NFS_TERMINATE_CXX_PROCESS_SYMBOL ",%eax\n\t"  // 0x007D0A20
        "call *%eax\n"
        "1:\n\t"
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
