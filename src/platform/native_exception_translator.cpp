#include "platform/native_exception_translator.h"
#include "game/runtime/security_cookie_storage.h"

#include "game/runtime/thread_record.h"
#include "game/runtime/exceptions/exception_frame_dispatch.h"
#include "platform/native_catch_frame.h"

namespace nfs::platform {

#define NFS_TRANSLATOR_GUARD_SYMBOL "nfs_handle_exception_translator_guard"

int HandleTranslatorGuard(void*, void*, void*, void*)
    __asm__(NFS_TRANSLATOR_GUARD_SYMBOL);

// 0x007C4E10, 220 bytes. _CallSETranslator(exception, registration,
// context, dispatcher, FuncInfo, catch depth, marker). With exception ==
// 0x123 it stores its resume point into *registration and answers 1.
// Otherwise it builds a guard record at ebp-0x28 -- next, the guard
// handler 0x007C4EF0, the cookie from 0x00906980, the FuncInfo, the
// registration, the catch depth, the marker, esp, ebp, and a
// "did unwind" flag 0 -- links it into fs:0, sets the answer to 1 and
// calls the thread's translator (per-thread data 0x007CD100, +0x74) with
// the exception code (+0) and the pointers pair [exception, context];
// a translator that returns sets the answer to 0. The resume point
// (0x007C4EBE in the original) unlinks the record: after an unwind (flag
// set) by relinking the current chain under it, otherwise by restoring
// its `next`. Answers the answer. The per-thread call goes through eax,
// which is pushed before and receives its answer. cdecl, seven words,
// bare `ret`.
__attribute__((naked, used, noipa)) int InvokeStructuredExceptionTranslator(
    void* /*exception*/, void* /*registration*/, void* /*context*/,
    void* /*dispatcher*/, void* /*info*/, int /*depth*/,
    void* /*marker*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "subl $0x34,%esp\n\t"
        "pushl %ebx\n\t"
        "cmpl $0x123,0x8(%ebp)\n\t"
        "jne 1f\n\t"
        "movl $2f,%eax\n\t"
        "movl 0xc(%ebp),%ecx\n\t"
        "movl %eax,(%ecx)\n\t"
        "movl $0x1,%eax\n\t"
        "jmp 5f\n"
        "1:\n\t"
        "movl $0x0,-0x28(%ebp)\n\t"
        "movl $" NFS_TRANSLATOR_GUARD_SYMBOL ",-0x24(%ebp)\n\t"  // 0x007C4EF0
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%eax\n\t"
        "movl %eax,-0x20(%ebp)\n\t"
        "movl 0x18(%ebp),%ecx\n\t"
        "movl %ecx,-0x1c(%ebp)\n\t"
        "movl 0xc(%ebp),%edx\n\t"
        "movl %edx,-0x18(%ebp)\n\t"
        "movl 0x1c(%ebp),%eax\n\t"
        "movl %eax,-0x14(%ebp)\n\t"
        "movl 0x20(%ebp),%ecx\n\t"
        "movl %ecx,-0x10(%ebp)\n\t"
        "movl $0x0,-0xc(%ebp)\n\t"
        "movl $0x0,-0x8(%ebp)\n\t"
        "movl $0x0,-0x4(%ebp)\n\t"
        "movl %esp,-0xc(%ebp)\n\t"
        "movl %ebp,-0x8(%ebp)\n\t"
        "movl %fs:0x0,%eax\n\t"
        "movl %eax,-0x28(%ebp)\n\t"
        "leal -0x28(%ebp),%eax\n\t"
        "movl %eax,%fs:0x0\n\t"
        "movl $0x1,-0x34(%ebp)\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "movl %edx,-0x30(%ebp)\n\t"
        "movl 0x10(%ebp),%eax\n\t"
        "movl %eax,-0x2c(%ebp)\n\t"
        "leal -0x30(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "movl (%edx),%eax\n\t"
        "pushl %eax\n\t"
        "movl $" NFS_CURRENT_THREAD_RECORD_SYMBOL ",%eax\n\t"  // 0x007CD100
        "call *%eax\n\t"
        "call *0x74(%eax)\n\t"
        "addl $0x8,%esp\n\t"
        "movl $0x0,-0x34(%ebp)\n"
        "2:\n\t"
        "cmpl $0x0,-0x4(%ebp)\n\t"
        "je 3f\n\t"
        "movl %fs:0x0,%ebx\n\t"
        "movl (%ebx),%eax\n\t"
        "movl -0x28(%ebp),%ebx\n\t"
        "movl %eax,(%ebx)\n\t"
        "movl %ebx,%fs:0x0\n\t"
        "jmp 4f\n"
        "3:\n\t"
        "movl -0x28(%ebp),%eax\n\t"
        "movl %eax,%fs:0x0\n"
        "4:\n\t"
        "movl -0x34(%ebp),%eax\n"
        "5:\n\t"
        "popl %ebx\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret");
}

// 0x007C4EF0, 194 bytes. TranslatorGuardHandler(exception, guard,
// context, dispatcher): clears the direction flag; a guard whose cookie
// (+8) is not the value at 0x00906980 marks the exception
// nested-invalid (+4 |= 8), answer 1. An unwind (+4 & 0x66) sets the
// guard's "did unwind" flag (+0x24), answer 1. Otherwise the exception
// the translator threw goes to __InternalCxxFrameHandler (0x007CF6F0)
// with the guarded registration (+0x10), the context, no dispatcher, the
// FuncInfo (+0xC), the catch depth (+0x14), the marker (+0x18) and
// recursive 1; if nothing unwound meanwhile the nested frames are
// unwound (0x007C4C70, stdcall, the guard and the exception); then the
// resume point of 0x007C4E10 is fetched through the magic call (0x123,
// into the local [ebp-4]) and entered with the guard's esp (+0x1C) and
// ebp (+0x20). The `mov eax,1` after the jump is never reached and is
// kept. Calls go through eax, whose values are pushed before or
// reloaded after. cdecl, four words, bare `ret`.
__attribute__((naked, used, noipa)) int HandleTranslatorGuard(
    void* /*exception*/, void* /*guard*/, void* /*context*/,
    void* /*dispatcher*/) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "pushl %ecx\n\t"
        "pushl %ebx\n\t"
        "cld\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "movl 0x8(%eax),%ecx\n\t"
        "cmpl " NFS_ASM_SECURITY_COOKIE_WORD ",%ecx\n\t"
        "je 1f\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "movl 0x4(%edx),%eax\n\t"
        "orl $0x8,%eax\n\t"
        "movl 0x8(%ebp),%ecx\n\t"
        "movl %eax,0x4(%ecx)\n\t"
        "movl $0x1,%eax\n\t"
        "jmp 4f\n"
        "1:\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "movl 0x4(%edx),%eax\n\t"
        "andl $0x66,%eax\n\t"
        "je 2f\n\t"
        "movl 0xc(%ebp),%ecx\n\t"
        "movl $0x1,0x24(%ecx)\n\t"
        "movl $0x1,%eax\n\t"
        "jmp 4f\n"
        "2:\n\t"
        "pushl $0x1\n\t"
        "movl 0xc(%ebp),%edx\n\t"
        "movl 0x18(%edx),%eax\n\t"
        "pushl %eax\n\t"
        "movl 0xc(%ebp),%ecx\n\t"
        "movl 0x14(%ecx),%edx\n\t"
        "pushl %edx\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "movl 0xc(%eax),%ecx\n\t"
        "pushl %ecx\n\t"
        "pushl $0x0\n\t"
        "movl 0x10(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "movl 0x10(%eax),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl 0x8(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl $" NFS_DISPATCH_CXX_FRAME_SYMBOL ",%eax\n\t"  // 0x007CF6F0
        "call *%eax\n\t"
        "addl $0x20,%esp\n\t"
        "movl 0xc(%ebp),%eax\n\t"
        "cmpl $0x0,0x24(%eax)\n\t"
        "jne 3f\n\t"
        "movl 0x8(%ebp),%ecx\n\t"
        "pushl %ecx\n\t"
        "movl 0xc(%ebp),%edx\n\t"
        "pushl %edx\n\t"
        "movl $" NFS_UNWIND_NESTED_CXX_FRAMES_SYMBOL ",%eax\n\t"  // 0x007C4C70
        "call *%eax\n"
        "3:\n\t"
        "pushl $0x0\n\t"
        "pushl $0x0\n\t"
        "pushl $0x0\n\t"
        "pushl $0x0\n\t"
        "pushl $0x0\n\t"
        "leal -0x4(%ebp),%eax\n\t"
        "pushl %eax\n\t"
        "pushl $0x123\n\t"
        "movl $" NFS_INVOKE_EXCEPTION_TRANSLATOR_SYMBOL ",%eax\n\t"  // 0x007C4E10
        "call *%eax\n\t"
        "addl $0x1c,%esp\n\t"
        "movl -0x4(%ebp),%eax\n\t"
        "movl 0xc(%ebp),%ebx\n\t"
        "movl 0x1c(%ebx),%esp\n\t"
        "movl 0x20(%ebx),%ebp\n\t"
        "jmp *%eax\n\t"
        "movl $0x1,%eax\n"
        "4:\n\t"
        "popl %ebx\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret");
}

}  // namespace nfs::platform
