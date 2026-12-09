#pragma once

#include "platform/legacy_abi.h"

namespace nfs::platform {

using ProcessHandleFunction = void* NFS_PLATFORM_CALL();
ProcessHandleFunction* CaptureCurrentProcess();

// Handles, native synchronization storage and callback addresses are opaque.
// Ownership and result words follow the existing game callers.
int CloseHandle(void* handle);
void* CreateEvent(void* attributes, int manual, int initial, const char* name);
void* CurrentThread();
void* CurrentProcess();
unsigned CurrentThreadId();
int ThreadExitCode(void* handle, void* code);
unsigned ResumeThread(void* handle);
unsigned SuspendThread(void* handle);
int SetEvent(void* handle);
int ResetEvent(void* handle);
int SetThreadPriority(void* handle, int priority);
int ThreadPriority(void* handle);
unsigned SleepAlertable(unsigned milliseconds, int alertable);
int TerminateThread(void* handle, unsigned code);
void ExitThread(unsigned code);
unsigned WaitForObject(void* handle, unsigned milliseconds);
void EnterCriticalSection(void* section);
void LeaveCriticalSection(void* section);
void DeleteCriticalSection(void* section);
void InitializeCriticalSection(void* section);
bool InitializeCriticalSectionWithSpin(void* section, unsigned spin);
void* CreateSemaphore(void* attributes, long initial, long maximum, const char* name);
int ReleaseSemaphore(void* handle, long count, long* previous);
unsigned CreateThread(void* attributes, unsigned stackSize, unsigned entry, void* argument, unsigned flags, unsigned* id);
unsigned LastSystemError();
unsigned AllocateThreadLocalSlot();
int SetThreadLocalValue(unsigned slot, void* value);
void* ThreadLocalValue(unsigned slot);
void ReadSystemInfo(void* info);
int DuplicateHandle(void* source, void* handle, void* target, void* out, unsigned access, int inherit, unsigned options);
int SetWaitableTimer(void* timer, const void* due, int period, void* routine, void* argument, int resume);
void* CreateWaitableTimer(void* attributes, int manual, const char* name);
unsigned SetThreadAffinity(void* handle, unsigned mask);
int SetProcessAffinity(void* handle, unsigned mask);
int SetProcessPriority(void* handle, unsigned priority);
int ProcessAffinity(void* handle, void* processMask, void* systemMask);
unsigned ProcessPriority(void* handle);
unsigned InterlockedIncrement(volatile void* value);
unsigned InterlockedDecrement(volatile void* value);
unsigned QueueThreadCallback(unsigned routine, void* handle, unsigned argument);
void WriteDebuggerText(const char* text);
long OpenRegistryKey(void* parent, const char* name, void** key);
long QueryRegistryValue(void* key, const char* name, unsigned* reserved, unsigned* type, void* data, unsigned* size);
long CloseRegistryKey(void* key);

using CurrentThreadIdCallback = unsigned NFS_PLATFORM_CALL();
CurrentThreadIdCallback* CaptureCurrentThreadId();

using EnterCriticalSectionCallback = void NFS_PLATFORM_CALL(void*);
EnterCriticalSectionCallback* CaptureEnterCriticalSection();

using InterlockedDecrementCallback = unsigned NFS_PLATFORM_CALL(volatile void*);
InterlockedDecrementCallback* CaptureInterlockedDecrement();

using InterlockedIncrementCallback = unsigned NFS_PLATFORM_CALL(volatile void*);
InterlockedIncrementCallback* CaptureInterlockedIncrement();

using LeaveCriticalSectionCallback = void NFS_PLATFORM_CALL(void*);
LeaveCriticalSectionCallback* CaptureLeaveCriticalSection();

void* ModuleHandle(const char* name);

// Native records and protection words retain their Windows binary meanings.
void* CreateMutex(void* attributes, int owner, const char* name);
int ReleaseMutex(void* handle);
int ReadHostVersion(void* info);
int ProtectMemory(void* address, unsigned size, unsigned protection, unsigned* previous);

using CloseHandleCallback = int NFS_PLATFORM_CALL(void*);
CloseHandleCallback* CaptureCloseHandle();


}  // namespace nfs::platform
