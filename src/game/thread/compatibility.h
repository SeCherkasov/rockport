#pragma once

#include "core/original.h"

// Legacy entry signatures retained by the platform service adapters.
namespace nfs::thread {

unsigned NFS_STDCALL TlsAlloc_85d404();

unsigned NFS_STDCALL TlsSetValue_85d416(unsigned index, void* value);

void* NFS_STDCALL TlsGetValue_85d41c(unsigned index);

void NFS_STDCALL GetSystemInfo_85d4e8(void* info);

unsigned NFS_STDCALL DuplicateHandle_85d51e(void* from_process,
                                            void* handle, void* to_process,
                                            void** out, unsigned access,
                                            unsigned inherit,
                                            unsigned options);

unsigned NFS_STDCALL TerminateThread_85d524(void* thread, unsigned code);

unsigned NFS_STDCALL SleepEx_85d52a(unsigned milliseconds,
                                    unsigned alertable);

unsigned NFS_STDCALL GetExitCodeThread_85d530(void* thread, void* code);

unsigned NFS_STDCALL SetWaitableTimer_85d536(void* timer, const void* due,
                                             int period, void* routine,
                                             void* argument,
                                             unsigned resume);

unsigned NFS_STDCALL WaitForSingleObject_85d53c(void* handle,
                                                unsigned milliseconds);

unsigned NFS_STDCALL SystemTimeToFileTime_85d542(void* system,
                                                 void* file);

void NFS_STDCALL GetSystemTime_85d548(void* time);

void* NFS_STDCALL CreateWaitableTimerA_85d54e(void* attributes,
                                              unsigned manual,
                                              const char* name);

void* NFS_STDCALL CreateEventA_85d55a(void* attributes, unsigned manual,
                                      unsigned initial, const char* name);

unsigned NFS_STDCALL ResetEvent_85d560(void* event);

void* NFS_STDCALL CreateSemaphoreA_85d59c(void* attributes, long initial,
                                          long maximum, const char* name);

unsigned NFS_STDCALL ReleaseSemaphore_85d5a2(void* semaphore, long count,
                                             long* previous);

unsigned NFS_STDCALL SetThreadAffinityMask_85d5a8(void* thread,
                                                  unsigned mask);

unsigned NFS_STDCALL QueueUserAPC_85d5ae(void* routine, void* thread,
                                         unsigned argument);

unsigned NFS_STDCALL SuspendThread_7c3f88(void* thread);

unsigned NFS_STDCALL ResumeThread_7c3f8e(void* thread);

unsigned NFS_STDCALL SetProcessAffinity_7c3fb2(void* process,
                                               unsigned mask);

unsigned NFS_STDCALL SetThreadPriority_7c3fb8(void* thread,
                                              unsigned priority);

unsigned NFS_STDCALL SetPriorityClass_7c3fbe(void* process,
                                             unsigned priority_class);

unsigned NFS_STDCALL GetProcessAffinity_7c3fc4(void* process,
                                               void* process_mask,
                                               void* system_mask);

unsigned NFS_STDCALL GetThreadPriority_7c3fca(void* thread);

unsigned NFS_STDCALL GetPriorityClass_7c3fd0(void* process);

void* NFS_STDCALL GetCurrentThread_7c3fd6();

void* NFS_STDCALL GetCurrentProcess_7c3fdc();

unsigned NFS_STDCALL InterlockedIncrement_7c4024(void* value);

unsigned NFS_STDCALL InterlockedDecrement_7c402a(void* value);

long NFS_STDCALL RegOpenKeyA_86207a(void* parent, const char* name,
                                    void** key);

}  // namespace nfs::thread
