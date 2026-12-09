#include "game/thread/main_thread_handle.h"
#include "game/thread/cooperative_timer_storage.h"
#include "platform/imports.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::thread {
namespace {
using cooperative_timer_storage::State;
using cooperative_timer_storage::kMainThreadHandleAddress;

volatile unsigned& CapturedWord() { return State().overlap.mainThread.captured; }
volatile unsigned& IdWord() { return State().overlap.mainThread.id; }
volatile unsigned& HandleWord() { return State().overlap.mainThread.handle; }

// The four outgoing DuplicateHandle words remain live through all callbacks.
// Original IAT callbacks retain their stdcall cleanup; EBP anchors this frame.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
DuplicateCurrentThread(unsigned id) {
    asm volatile("push $2\n\tpush $0\n\tpush $0\n\t"
                 "movl " NFS_ASM_IMPORT(GetCurrentProcess) ",%%esi\n\t"  // CurrentProcess
                 "push $%c[handleAddress]\n\t"
                 "movl %[id],%%eax\n\t"
                 "movl %%eax,%[idWord]\n\t"
                 "call *%%esi\n\tpush %%eax\n\t"
                 "call *" NFS_ASM_IMPORT(GetCurrentThread) "\n\t"     // CurrentThread
                 "push %%eax\n\tcall *%%esi\n\tpush %%eax\n\t"
                 "call *" NFS_ASM_IMPORT(DuplicateHandle)              // DuplicateHandle, RET28
                 : [idWord] "=m"(State().overlap.mainThread.id)
                 : [id] "m"(id), [handleAddress] "i"(kMainThreadHandleAddress)
                 : "eax", "ecx", "edx", "esi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// The original handle is already an outgoing argument when capture is disarmed.
// GCC may keep this asm-only helper frameless; describe its pending word.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
CloseCapturedThread() {
    asm volatile("pushl %[handle]\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "andl $0,%[captured]\n\t"
                 "call *" NFS_ASM_IMPORT(CloseHandle) "\n\t.cfi_adjust_cfa_offset -4"  // CloseHandle, RET4
                 : [captured] "+m"(State().overlap.mainThread.captured)
                 : [handle] "m"(State().overlap.mainThread.handle)
                 : "eax", "ecx", "edx", "cc", "memory",
                     "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

// 0x007EC1F9: capture once, publishing the flag after DuplicateHandle.
void MainThreadHandle::Capture() {
    if (CapturedWord() != 0) return;
    const unsigned id = platform::CurrentThreadId();
    DuplicateCurrentThread(id);
    CapturedWord() = 1;
}

// 0x007EC23D: disarm before closing; leave the handle visible to the callback.
void MainThreadHandle::Release() {
    if (CapturedWord() == 0) return;
    CloseCapturedThread();
    HandleWord() = 0;
    IdWord() = 0;
}

unsigned MainThreadHandle::Id() { return IdWord(); }
void* MainThreadHandle::Handle() { return reinterpret_cast<void*>(HandleWord()); }

}  // namespace nfs::thread

NFS_BIND_CODE(0x007ec1f9, nfs::thread::MainThreadHandle::Capture);
NFS_DIAGNOSTIC_CODE(0x007ec1f9, nfs::thread::MainThreadHandle::Capture);
NFS_BIND_CODE(0x007ec23d, nfs::thread::MainThreadHandle::Release);
NFS_DIAGNOSTIC_CODE(0x007ec23d, nfs::thread::MainThreadHandle::Release);
