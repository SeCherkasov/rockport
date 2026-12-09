#include "game/thread/thread_handle.h"
#include <cstddef>
#include "game/thread/main_thread_handle.h"
#include "game/thread/periodic_timer.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::thread {
namespace {
struct __attribute__((may_alias)) Record {
    unsigned unk_00;
    void* volatile handle;
    unsigned volatile id;
};
struct __attribute__((may_alias)) WaitArguments {
    unsigned volatile record;
    int volatile timeout;
};
static_assert(offsetof(Record, handle) == 4);
static_assert(offsetof(Record, id) == 8);
Record& Storage(void* record) { return *static_cast<Record*>(record); }
bool IsCallingThread(void* record) {
    return record == reinterpret_cast<void*>(0xffffffffu);
}
void* ResolveHandle(void* record) {
    if (record == nullptr) return MainThreadHandle::Handle();
    if (IsCallingThread(record)) return platform::CurrentThread();
    return Storage(record).handle;
}
int NativePriority(int level) {
    switch (level) {
        case -3: return -15;
        case -2: return -2;
        case -1: return -1;
        case 1: return 1;
        case 2: return 2;
        case 3: return 15;
        default: return 0;
    }
}
bool __attribute__((noipa)) PollArgument(unsigned volatile* argument) {
    void* const record = reinterpret_cast<void*>(*argument);
    void* const handle = Storage(record).handle;
    // Native GetExitCodeThread writes the original incoming argument cell.
    if (platform::ThreadExitCode(handle, const_cast<unsigned*>(argument)) == 0)
        return false;
    return *argument != 0x103u;
}
bool __attribute__((noipa)) WaitArgumentsUntilStopped(WaitArguments* arguments) {
    const unsigned start = PeriodicTimer::Ticks();
    const unsigned deadlineBits = start + static_cast<unsigned>(arguments->timeout);
    const int deadline = __builtin_bit_cast(int, deadlineBits);
    for (;;) {
        const bool done = ThreadHandle::HasStopped(
            reinterpret_cast<void*>(arguments->record));
        if (done) return done;
        if (arguments->timeout == 0) continue;
        const unsigned now = PeriodicTimer::Ticks();
        if (deadline < __builtin_bit_cast(int, now)) return done;
    }
}
}  // namespace

int ThreadHandle::TerminateAndClose(void* record) {
    void* const handle = IsCallingThread(record)
        ? platform::CurrentThread() : Storage(record).handle;
    if (handle != nullptr) {
#if defined(__linux__)
        // Shutdown paths may already have waited for this worker to exit.
        // Closing a signalled thread needs no unsupported forced termination.
        if (handle == platform::CurrentThread() ||
            platform::WaitForObject(handle, 0) != 0u)
#endif
            platform::TerminateThread(handle, 0);
    }
    return platform::CloseHandle(handle);
}
bool ThreadHandle::IsCurrent(void* record) {
    if (record == nullptr) {
        const unsigned current = platform::CurrentThreadId();
        return current == MainThreadHandle::Id();
    }
    if (IsCallingThread(record)) return true;
    const unsigned current = platform::CurrentThreadId();
    return Storage(record).id == current;
}
int ThreadHandle::Priority(void* record) {
    void* const handle=ResolveHandle(record);
    if(handle==nullptr)return 0;
    switch(platform::ThreadPriority(handle)) {
        case -15:return -3;
        case -2:return -2;
        case -1:return -1;
        case 1:return 1;
        case 2:return 2;
        case 15:return 3;
        default:return 0;
    }
}
bool __attribute__((noipa)) ThreadHandle::SetPriority(void* record, int volatile level) {
    void* const handle = ResolveHandle(record);
    if (handle != nullptr) platform::SetThreadPriority(handle, NativePriority(level));
    return true;
}
bool ThreadHandle::HasStopped(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&PollArgument) : "memory");
}
bool ThreadHandle::WaitStopped(void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&WaitArgumentsUntilStopped) : "memory");
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x007ec268, nfs::thread::ThreadHandle::TerminateAndClose);
NFS_DIAGNOSTIC_CODE(0x007ec268, nfs::thread::ThreadHandle::TerminateAndClose);
NFS_BIND_CODE(0x007ec2d0, nfs::thread::ThreadHandle::IsCurrent);
NFS_DIAGNOSTIC_CODE(0x007ec2d0, nfs::thread::ThreadHandle::IsCurrent);
NFS_BIND_CODE(0x007ec377, nfs::thread::ThreadHandle::SetPriority);
NFS_DIAGNOSTIC_CODE(0x007ec377, nfs::thread::ThreadHandle::SetPriority);
NFS_BIND_CODE(0x007ec3ea, nfs::thread::ThreadHandle::HasStopped);
NFS_DIAGNOSTIC_CODE(0x007ec3ea, nfs::thread::ThreadHandle::HasStopped);
NFS_BIND_CODE(0x007ec413, nfs::thread::ThreadHandle::WaitStopped);
NFS_DIAGNOSTIC_CODE(0x007ec413, nfs::thread::ThreadHandle::WaitStopped);

NFS_BIND_CODE(0x007ec30a,nfs::thread::ThreadHandle::Priority);
NFS_DIAGNOSTIC_CODE(0x007ec30a,nfs::thread::ThreadHandle::Priority);
