#include "game/thread/compatibility.h"
#include "core/hook.h"
#include "platform/threads.h"
#include "platform/clock.h"

// Legacy entries preserve their original ABI and delegate native work to platform services.

namespace nfs::thread {

// kernelimports compatibility entries.
// 0x0085D404, 6 bytes. TlsAlloc (slot 0x00890200). stdcall, no words.
unsigned NFS_STDCALL TlsAlloc_85d404() {
    return ::nfs::platform::AllocateThreadLocalSlot();
}

// 0x0085D416, 6 bytes. TlsSetValue (slot 0x0089020C): index, value.
// stdcall, two words.
unsigned NFS_STDCALL TlsSetValue_85d416(unsigned index, void* value) {
    return ::nfs::platform::SetThreadLocalValue(
        index, value);
}

// 0x0085D41C, 6 bytes. TlsGetValue (slot 0x00890210): index. stdcall,
// one word.
void* NFS_STDCALL TlsGetValue_85d41c(unsigned index) {
    return ::nfs::platform::ThreadLocalValue(index);
}

// 0x0085D4E8, 6 bytes. GetSystemInfo (slot 0x00890298): SYSTEM_INFO out.
// stdcall, one word.
void NFS_STDCALL GetSystemInfo_85d4e8(void* info) {
    ::nfs::platform::ReadSystemInfo(info);
}

// 0x0085D51E, 6 bytes. DuplicateHandle (slot 0x008902BC): source process,
// source handle, target process, target handle out, access, inherit,
// options. stdcall, seven words.

unsigned NFS_STDCALL DuplicateHandle_85d51e(void* from_process,
                                            void* handle, void* to_process,
                                            void** out, unsigned access,
                                            unsigned inherit,
                                            unsigned options) {
    return ::nfs::platform::DuplicateHandle(
        from_process, handle, to_process, out, access, inherit, options);
}

// 0x0085D524, 6 bytes. TerminateThread (slot 0x008902C0): thread, exit
// code. stdcall, two words.
unsigned NFS_STDCALL TerminateThread_85d524(void* thread, unsigned code) {
    return ::nfs::platform::TerminateThread(thread, code);
}

// 0x0085D52A, 6 bytes. SleepEx (slot 0x008902C4): milliseconds,
// alertable. stdcall, two words.
unsigned NFS_STDCALL SleepEx_85d52a(unsigned milliseconds,
                                    unsigned alertable) {
    return ::nfs::platform::SleepAlertable(milliseconds, alertable);
}

// 0x0085D530, 6 bytes. GetExitCodeThread (slot 0x008902C8): thread, code
// out. stdcall, two words.
unsigned NFS_STDCALL GetExitCodeThread_85d530(void* thread, void* code) {
    return ::nfs::platform::ThreadExitCode(thread, code);
}

// 0x0085D536, 6 bytes. SetWaitableTimer (slot 0x008902CC): timer, due
// time, period, completion routine, its argument, resume flag. stdcall,
// six words.

unsigned NFS_STDCALL SetWaitableTimer_85d536(void* timer, const void* due,
                                             int period, void* routine,
                                             void* argument,
                                             unsigned resume) {
    return ::nfs::platform::SetWaitableTimer(timer, due, period,
                                                  routine, argument,
                                                  resume);
}

// 0x0085D53C, 6 bytes. WaitForSingleObject (slot 0x008902D0): handle,
// milliseconds. stdcall, two words.
unsigned NFS_STDCALL WaitForSingleObject_85d53c(void* handle,
                                                unsigned milliseconds) {
    return ::nfs::platform::WaitForObject(handle, milliseconds);
}

// 0x0085D542, 6 bytes. SystemTimeToFileTime (slot 0x008902D4):
// SYSTEMTIME, FILETIME out. stdcall, two words.
unsigned NFS_STDCALL SystemTimeToFileTime_85d542(void* system,
                                                 void* file) {
    return ::nfs::platform::SystemTimeToFileTime(system, file);
}

// 0x0085D548, 6 bytes. GetSystemTime (slot 0x008901A0): SYSTEMTIME out.
// stdcall, one word.
void NFS_STDCALL GetSystemTime_85d548(void* time) {
    ::nfs::platform::ReadSystemTime(time);
}

// 0x0085D54E, 6 bytes. CreateWaitableTimerA (slot 0x0089019C):
// attributes, manual reset, name. stdcall, three words.
void* NFS_STDCALL CreateWaitableTimerA_85d54e(void* attributes,
                                              unsigned manual,
                                              const char* name) {
    return ::nfs::platform::CreateWaitableTimer(attributes, manual, name);
}

// 0x0085D55A, 6 bytes. CreateEventA (slot 0x00890194): attributes, manual
// reset, initial state, name. stdcall, four words.

void* NFS_STDCALL CreateEventA_85d55a(void* attributes, unsigned manual,
                                      unsigned initial, const char* name) {
    return ::nfs::platform::CreateEvent(attributes, manual,
                                                     initial, name);
}

// 0x0085D560, 6 bytes. ResetEvent (slot 0x00890178): event. stdcall, one
// word.
unsigned NFS_STDCALL ResetEvent_85d560(void* event) {
    return ::nfs::platform::ResetEvent(event);
}

// 0x0085D59C, 6 bytes. CreateSemaphoreA (slot 0x00890150): attributes,
// initial count, maximum count, name. stdcall, four words.

void* NFS_STDCALL CreateSemaphoreA_85d59c(void* attributes, long initial,
                                          long maximum, const char* name) {
    return ::nfs::platform::CreateSemaphore(
        attributes, initial, maximum, name);
}

// 0x0085D5A2, 6 bytes. ReleaseSemaphore (slot 0x0089014C): semaphore,
// release count, previous count out. stdcall, three words.
unsigned NFS_STDCALL ReleaseSemaphore_85d5a2(void* semaphore, long count,
                                             long* previous) {
    return ::nfs::platform::ReleaseSemaphore(semaphore, count, previous);
}

// 0x0085D5A8, 6 bytes. SetThreadAffinityMask (slot 0x00890148): thread,
// mask; answers the previous mask. stdcall, two words.
unsigned NFS_STDCALL SetThreadAffinityMask_85d5a8(void* thread,
                                                  unsigned mask) {
    return ::nfs::platform::SetThreadAffinity(thread, mask);
}

// 0x0085D5AE, 6 bytes. QueueUserAPC (slot 0x00890144): routine, thread,
// its argument. stdcall, three words.
unsigned NFS_STDCALL QueueUserAPC_85d5ae(void* routine, void* thread,
                                         unsigned argument) {
    return ::nfs::platform::QueueThreadCallback(reinterpret_cast<unsigned>(routine), thread, argument);
}

// kernelimports2 compatibility entries.
// 0x007C3F88, 6 bytes. SuspendThread (slot 0x008900F4): thread; answers
// the previous suspend count. stdcall, one word.
unsigned NFS_STDCALL SuspendThread_7c3f88(void* thread) {
    return ::nfs::platform::SuspendThread(thread);
}

// 0x007C3F8E, 6 bytes. ResumeThread (slot 0x008900F0): thread; answers
// the previous suspend count. stdcall, one word.
unsigned NFS_STDCALL ResumeThread_7c3f8e(void* thread) {
    return ::nfs::platform::ResumeThread(thread);
}

// 0x007C3FB2, 6 bytes. SetProcessAffinityMask (slot 0x008900D8):
// process, mask. stdcall, two words.
unsigned NFS_STDCALL SetProcessAffinity_7c3fb2(void* process,
                                               unsigned mask) {
    return ::nfs::platform::SetProcessAffinity(process, mask);
}

// 0x007C3FB8, 6 bytes. SetThreadPriority (slot 0x008900D4): thread,
// priority. stdcall, two words.
unsigned NFS_STDCALL SetThreadPriority_7c3fb8(void* thread,
                                              unsigned priority) {
    return ::nfs::platform::SetThreadPriority(thread, priority);
}

// 0x007C3FBE, 6 bytes. SetPriorityClass (slot 0x008900D0): process,
// class. stdcall, two words.
unsigned NFS_STDCALL SetPriorityClass_7c3fbe(void* process,
                                             unsigned priority_class) {
    return ::nfs::platform::SetProcessPriority(process, priority_class);
}

// 0x007C3FC4, 6 bytes. GetProcessAffinityMask (slot 0x008900CC):
// process, process mask out, system mask out. stdcall, three words.
unsigned NFS_STDCALL GetProcessAffinity_7c3fc4(void* process,
                                               void* process_mask,
                                               void* system_mask) {
    return ::nfs::platform::ProcessAffinity(process, process_mask,
                                         system_mask);
}

// 0x007C3FCA, 6 bytes. GetThreadPriority (slot 0x008900C8): thread.
// stdcall, one word.
unsigned NFS_STDCALL GetThreadPriority_7c3fca(void* thread) {
    return ::nfs::platform::ThreadPriority(thread);
}

// 0x007C3FD0, 6 bytes. GetPriorityClass (slot 0x00890064): process.
// stdcall, one word.
unsigned NFS_STDCALL GetPriorityClass_7c3fd0(void* process) {
    return ::nfs::platform::ProcessPriority(process);
}

// 0x007C3FD6, 6 bytes. GetCurrentThread (slot 0x00890068): answers the
// pseudo handle. stdcall, no words.
void* NFS_STDCALL GetCurrentThread_7c3fd6() {
    return ::nfs::platform::CurrentThread();
}

// 0x007C3FDC, 6 bytes. GetCurrentProcess (slot 0x0089006C): answers the
// pseudo handle. stdcall, no words.
void* NFS_STDCALL GetCurrentProcess_7c3fdc() {
    return ::nfs::platform::CurrentProcess();
}

// 0x007C4024, 6 bytes. InterlockedIncrement (slot 0x0089009C): the word
// to increment; answers the new value. stdcall, one word.
unsigned NFS_STDCALL InterlockedIncrement_7c4024(void* value) {
    return ::nfs::platform::InterlockedIncrement(value);
}

// 0x007C402A, 6 bytes. InterlockedDecrement (slot 0x008900A0): the word
// to decrement; answers the new value. stdcall, one word.
unsigned NFS_STDCALL InterlockedDecrement_7c402a(void* value) {
    return ::nfs::platform::InterlockedDecrement(value);
}

// advapiimports compatibility entries.
// 0x0086207A, 6 bytes. RegOpenKeyA (slot 0x00890014): parent key, sub key
// name, key out; answers the error code. stdcall, three words.

long NFS_STDCALL RegOpenKeyA_86207a(void* parent, const char* name,
                                    void** key) {
    return ::nfs::platform::OpenRegistryKey(parent, name, key);
}

}  // namespace nfs::thread

NFS_BIND_CODE(0x0085d404, nfs::thread::TlsAlloc_85d404);
NFS_DIAGNOSTIC_CODE(0x0085d404, nfs::thread::TlsAlloc_85d404);
NFS_BIND_CODE(0x0085d416, nfs::thread::TlsSetValue_85d416);
NFS_DIAGNOSTIC_CODE(0x0085d416, nfs::thread::TlsSetValue_85d416);
NFS_BIND_CODE(0x0085d41c, nfs::thread::TlsGetValue_85d41c);
NFS_DIAGNOSTIC_CODE(0x0085d41c, nfs::thread::TlsGetValue_85d41c);
NFS_BIND_CODE(0x0085d4e8, nfs::thread::GetSystemInfo_85d4e8);
NFS_DIAGNOSTIC_CODE(0x0085d4e8, nfs::thread::GetSystemInfo_85d4e8);
NFS_BIND_CODE(0x0085d51e, nfs::thread::DuplicateHandle_85d51e);
NFS_DIAGNOSTIC_CODE(0x0085d51e, nfs::thread::DuplicateHandle_85d51e);
NFS_BIND_CODE(0x0085d524, nfs::thread::TerminateThread_85d524);
NFS_DIAGNOSTIC_CODE(0x0085d524, nfs::thread::TerminateThread_85d524);
NFS_BIND_CODE(0x0085d52a, nfs::thread::SleepEx_85d52a);
NFS_DIAGNOSTIC_CODE(0x0085d52a, nfs::thread::SleepEx_85d52a);
NFS_BIND_CODE(0x0085d530, nfs::thread::GetExitCodeThread_85d530);
NFS_DIAGNOSTIC_CODE(0x0085d530, nfs::thread::GetExitCodeThread_85d530);
NFS_BIND_CODE(0x0085d536, nfs::thread::SetWaitableTimer_85d536);
NFS_DIAGNOSTIC_CODE(0x0085d536, nfs::thread::SetWaitableTimer_85d536);
NFS_BIND_CODE(0x0085d53c, nfs::thread::WaitForSingleObject_85d53c);
NFS_DIAGNOSTIC_CODE(0x0085d53c, nfs::thread::WaitForSingleObject_85d53c);
NFS_BIND_CODE(0x0085d542, nfs::thread::SystemTimeToFileTime_85d542);
NFS_DIAGNOSTIC_CODE(0x0085d542, nfs::thread::SystemTimeToFileTime_85d542);
NFS_BIND_CODE(0x0085d548, nfs::thread::GetSystemTime_85d548);
NFS_DIAGNOSTIC_CODE(0x0085d548, nfs::thread::GetSystemTime_85d548);
NFS_BIND_CODE(0x0085d54e, nfs::thread::CreateWaitableTimerA_85d54e);
NFS_DIAGNOSTIC_CODE(0x0085d54e, nfs::thread::CreateWaitableTimerA_85d54e);
NFS_BIND_CODE(0x0085d55a, nfs::thread::CreateEventA_85d55a);
NFS_DIAGNOSTIC_CODE(0x0085d55a, nfs::thread::CreateEventA_85d55a);
NFS_BIND_CODE(0x0085d560, nfs::thread::ResetEvent_85d560);
NFS_DIAGNOSTIC_CODE(0x0085d560, nfs::thread::ResetEvent_85d560);
NFS_BIND_CODE(0x0085d59c, nfs::thread::CreateSemaphoreA_85d59c);
NFS_DIAGNOSTIC_CODE(0x0085d59c, nfs::thread::CreateSemaphoreA_85d59c);
NFS_BIND_CODE(0x0085d5a2, nfs::thread::ReleaseSemaphore_85d5a2);
NFS_DIAGNOSTIC_CODE(0x0085d5a2, nfs::thread::ReleaseSemaphore_85d5a2);
NFS_BIND_CODE(0x0085d5a8, nfs::thread::SetThreadAffinityMask_85d5a8);
NFS_DIAGNOSTIC_CODE(0x0085d5a8, nfs::thread::SetThreadAffinityMask_85d5a8);
NFS_BIND_CODE(0x0085d5ae, nfs::thread::QueueUserAPC_85d5ae);
NFS_DIAGNOSTIC_CODE(0x0085d5ae, nfs::thread::QueueUserAPC_85d5ae);
NFS_BIND_CODE(0x007c3f88, nfs::thread::SuspendThread_7c3f88);
NFS_DIAGNOSTIC_CODE(0x007c3f88, nfs::thread::SuspendThread_7c3f88);
NFS_BIND_CODE(0x007c3f8e, nfs::thread::ResumeThread_7c3f8e);
NFS_DIAGNOSTIC_CODE(0x007c3f8e, nfs::thread::ResumeThread_7c3f8e);
NFS_BIND_CODE(0x007c3fb2, nfs::thread::SetProcessAffinity_7c3fb2);
NFS_DIAGNOSTIC_CODE(0x007c3fb2, nfs::thread::SetProcessAffinity_7c3fb2);
NFS_BIND_CODE(0x007c3fb8, nfs::thread::SetThreadPriority_7c3fb8);
NFS_DIAGNOSTIC_CODE(0x007c3fb8, nfs::thread::SetThreadPriority_7c3fb8);
NFS_BIND_CODE(0x007c3fbe, nfs::thread::SetPriorityClass_7c3fbe);
NFS_DIAGNOSTIC_CODE(0x007c3fbe, nfs::thread::SetPriorityClass_7c3fbe);
NFS_BIND_CODE(0x007c3fc4, nfs::thread::GetProcessAffinity_7c3fc4);
NFS_DIAGNOSTIC_CODE(0x007c3fc4, nfs::thread::GetProcessAffinity_7c3fc4);
NFS_BIND_CODE(0x007c3fca, nfs::thread::GetThreadPriority_7c3fca);
NFS_DIAGNOSTIC_CODE(0x007c3fca, nfs::thread::GetThreadPriority_7c3fca);
NFS_BIND_CODE(0x007c3fd0, nfs::thread::GetPriorityClass_7c3fd0);
NFS_DIAGNOSTIC_CODE(0x007c3fd0, nfs::thread::GetPriorityClass_7c3fd0);
NFS_BIND_CODE(0x007c3fd6, nfs::thread::GetCurrentThread_7c3fd6);
NFS_DIAGNOSTIC_CODE(0x007c3fd6, nfs::thread::GetCurrentThread_7c3fd6);
NFS_BIND_CODE(0x007c3fdc, nfs::thread::GetCurrentProcess_7c3fdc);
NFS_DIAGNOSTIC_CODE(0x007c3fdc, nfs::thread::GetCurrentProcess_7c3fdc);
NFS_BIND_CODE(0x007c4024, nfs::thread::InterlockedIncrement_7c4024);
NFS_DIAGNOSTIC_CODE(0x007c4024, nfs::thread::InterlockedIncrement_7c4024);
NFS_BIND_CODE(0x007c402a, nfs::thread::InterlockedDecrement_7c402a);
NFS_DIAGNOSTIC_CODE(0x007c402a, nfs::thread::InterlockedDecrement_7c402a);
NFS_BIND_CODE(0x0086207a, nfs::thread::RegOpenKeyA_86207a);
NFS_DIAGNOSTIC_CODE(0x0086207a, nfs::thread::RegOpenKeyA_86207a);
