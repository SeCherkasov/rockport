#include "platform/threads.h"
#include "platform/imports.h"

#include "core/original.h"

namespace nfs::platform {
namespace {

template <class Fn>
Fn* NativeImport(unsigned address) {
    Fn* function;
    __builtin_memcpy(&function, reinterpret_cast<const void*>(address), sizeof function);
    return function;
}






}  // namespace

ProcessHandleFunction* CaptureCurrentProcess() {
    return NativeImport<ProcessHandleFunction>(NFS_IMPORT_AT(GetCurrentProcess));
}

int CloseHandle(void* handle) {
    using NativeFn = int NFS_STDCALL(void* handle);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(CloseHandle))(handle);
}

void* CreateEvent(void* attributes, int manual, int initial, const char* name) {
    using NativeFn = void* NFS_STDCALL(void* attributes, int manual, int initial, const char* name);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(CreateEventA))(attributes, manual, initial, name);
}

void* CurrentThread() {
    using NativeFn = void* NFS_STDCALL();
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetCurrentThread))();
}

void* CurrentProcess() {
    using NativeFn = void* NFS_STDCALL();
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetCurrentProcess))();
}

unsigned CurrentThreadId() {
    using NativeFn = unsigned NFS_STDCALL();
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetCurrentThreadId))();
}

int ThreadExitCode(void* handle, void* code) {
    using NativeFn = int NFS_STDCALL(void* handle, void* code);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetExitCodeThread))(handle, code);
}

unsigned ResumeThread(void* handle) {
    using NativeFn = unsigned NFS_STDCALL(void* handle);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(ResumeThread))(handle);
}

unsigned SuspendThread(void* handle) {
    using NativeFn = unsigned NFS_STDCALL(void* handle);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(SuspendThread))(handle);
}

int SetEvent(void* handle) {
    using NativeFn = int NFS_STDCALL(void* handle);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(SetEvent))(handle);
}

int ResetEvent(void* handle) {
    using NativeFn = int NFS_STDCALL(void* handle);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(ResetEvent))(handle);
}

int SetThreadPriority(void* handle, int priority) {
    using NativeFn = int NFS_STDCALL(void* handle, int priority);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(SetThreadPriority))(handle, priority);
}

int ThreadPriority(void* handle) {
    using NativeFn = int NFS_STDCALL(void* handle);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetThreadPriority))(handle);
}

unsigned SleepAlertable(unsigned milliseconds, int alertable) {
    using NativeFn = unsigned NFS_STDCALL(unsigned milliseconds, int alertable);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(SleepEx))(milliseconds, alertable);
}

int TerminateThread(void* handle, unsigned code) {
    using NativeFn = int NFS_STDCALL(void* handle, unsigned code);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(TerminateThread))(handle, code);
}

void ExitThread(unsigned code) {
    using NativeFn = void NFS_STDCALL(unsigned code);
    NativeImport<NativeFn>(NFS_IMPORT_AT(ExitThread))(code);
}

unsigned WaitForObject(void* handle, unsigned milliseconds) {
    using NativeFn = unsigned NFS_STDCALL(void* handle, unsigned milliseconds);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(WaitForSingleObject))(handle, milliseconds);
}

void EnterCriticalSection(void* section) {
    using NativeFn = void NFS_STDCALL(void* section);
    NativeImport<NativeFn>(NFS_IMPORT_AT(EnterCriticalSection))(section);
}

void LeaveCriticalSection(void* section) {
    using NativeFn = void NFS_STDCALL(void* section);
    NativeImport<NativeFn>(NFS_IMPORT_AT(LeaveCriticalSection))(section);
}

void DeleteCriticalSection(void* section) {
    using NativeFn = void NFS_STDCALL(void* section);
    NativeImport<NativeFn>(NFS_IMPORT_AT(DeleteCriticalSection))(section);
}

void InitializeCriticalSection(void* section) {
    using NativeFn = void NFS_STDCALL(void* section);
    NativeImport<NativeFn>(NFS_IMPORT_AT(InitializeCriticalSection))(section);
}

void* CreateSemaphore(void* attributes, long initial, long maximum, const char* name) {
    using NativeFn = void* NFS_STDCALL(void* attributes, long initial, long maximum, const char* name);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(CreateSemaphoreA))(attributes, initial, maximum, name);
}

int ReleaseSemaphore(void* handle, long count, long* previous) {
    using NativeFn = int NFS_STDCALL(void* handle, long count, long* previous);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(ReleaseSemaphore))(handle, count, previous);
}

unsigned CreateThread(void* attributes, unsigned stackSize, unsigned entry, void* argument, unsigned flags, unsigned* id) {
    using NativeFn = unsigned NFS_STDCALL(void* attributes, unsigned stackSize, unsigned entry, void* argument, unsigned flags, unsigned* id);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(CreateThread))(attributes, stackSize, entry, argument, flags, id);
}

unsigned LastSystemError() {
    using NativeFn = unsigned NFS_STDCALL();
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetLastError))();
}

unsigned AllocateThreadLocalSlot() {
    using NativeFn = unsigned NFS_STDCALL();
    return NativeImport<NativeFn>(NFS_IMPORT_AT(TlsAlloc))();
}

int SetThreadLocalValue(unsigned slot, void* value) {
    using NativeFn = int NFS_STDCALL(unsigned slot, void* value);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(TlsSetValue))(slot, value);
}

void* ThreadLocalValue(unsigned slot) {
    using NativeFn = void* NFS_STDCALL(unsigned slot);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(TlsGetValue))(slot);
}

void ReadSystemInfo(void* info) {
    using NativeFn = void NFS_STDCALL(void* info);
    NativeImport<NativeFn>(NFS_IMPORT_AT(GetSystemInfo))(info);
}

int DuplicateHandle(void* source, void* handle, void* target, void* out, unsigned access, int inherit, unsigned options) {
    using NativeFn = int NFS_STDCALL(void* source, void* handle, void* target, void* out, unsigned access, int inherit, unsigned options);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(DuplicateHandle))(source, handle, target, out, access, inherit, options);
}

int SetWaitableTimer(void* timer, const void* due, int period, void* routine, void* argument, int resume) {
    using NativeFn = int NFS_STDCALL(void* timer, const void* due, int period, void* routine, void* argument, int resume);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(SetWaitableTimer))(timer, due, period, routine, argument, resume);
}

void* CreateWaitableTimer(void* attributes, int manual, const char* name) {
    using NativeFn = void* NFS_STDCALL(void* attributes, int manual, const char* name);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(CreateWaitableTimerA))(attributes, manual, name);
}

unsigned SetThreadAffinity(void* handle, unsigned mask) {
    using NativeFn = unsigned NFS_STDCALL(void* handle, unsigned mask);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(SetThreadAffinityMask))(handle, mask);
}

int SetProcessAffinity(void* handle, unsigned mask) {
    using NativeFn = int NFS_STDCALL(void* handle, unsigned mask);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(SetProcessAffinityMask))(handle, mask);
}

int SetProcessPriority(void* handle, unsigned priority) {
    using NativeFn = int NFS_STDCALL(void* handle, unsigned priority);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(SetPriorityClass))(handle, priority);
}

int ProcessAffinity(void* handle, void* processMask, void* systemMask) {
    using NativeFn = int NFS_STDCALL(void* handle, void* processMask, void* systemMask);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetProcessAffinityMask))(handle, processMask, systemMask);
}

unsigned ProcessPriority(void* handle) {
    using NativeFn = unsigned NFS_STDCALL(void* handle);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetPriorityClass))(handle);
}

unsigned InterlockedIncrement(volatile void* value) {
    using NativeFn = unsigned NFS_STDCALL(volatile void* value);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(InterlockedIncrement))(value);
}

unsigned InterlockedDecrement(volatile void* value) {
    using NativeFn = unsigned NFS_STDCALL(volatile void* value);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(InterlockedDecrement))(value);
}

unsigned QueueThreadCallback(unsigned routine, void* handle, unsigned argument) {
    using NativeFn = unsigned NFS_STDCALL(unsigned routine, void* handle, unsigned argument);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(QueueUserAPC))(routine, handle, argument);
}

void WriteDebuggerText(const char* text) {
    using NativeFn = void NFS_STDCALL(const char* text);
    NativeImport<NativeFn>(NFS_IMPORT_AT(OutputDebugStringA))(text);
}

long OpenRegistryKey(void* parent, const char* name, void** key) {
    using NativeFn = long NFS_STDCALL(void* parent, const char* name, void** key);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(RegOpenKeyA))(parent, name, key);
}

long QueryRegistryValue(void* key, const char* name, unsigned* reserved, unsigned* type, void* data, unsigned* size) {
    using NativeFn = long NFS_STDCALL(void* key, const char* name, unsigned* reserved, unsigned* type, void* data, unsigned* size);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(RegQueryValueExA))(key, name, reserved, type, data, size);
}

long CloseRegistryKey(void* key) {
    using NativeFn = long NFS_STDCALL(void* key);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(RegCloseKey))(key);
}

CurrentThreadIdCallback* CaptureCurrentThreadId() {
    return *reinterpret_cast<CurrentThreadIdCallback**>(NFS_IMPORT_AT(GetCurrentThreadId));
}

EnterCriticalSectionCallback* CaptureEnterCriticalSection() {
    return *reinterpret_cast<EnterCriticalSectionCallback**>(NFS_IMPORT_AT(EnterCriticalSection));
}

InterlockedDecrementCallback* CaptureInterlockedDecrement() {
    return *reinterpret_cast<InterlockedDecrementCallback**>(NFS_IMPORT_AT(InterlockedDecrement));
}

InterlockedIncrementCallback* CaptureInterlockedIncrement() {
    return *reinterpret_cast<InterlockedIncrementCallback**>(NFS_IMPORT_AT(InterlockedIncrement));
}

LeaveCriticalSectionCallback* CaptureLeaveCriticalSection() {
    return *reinterpret_cast<LeaveCriticalSectionCallback**>(NFS_IMPORT_AT(LeaveCriticalSection));
}

void* ModuleHandle(const char* name) {
    using NativeFn = void* NFS_STDCALL(const char* name);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetModuleHandleA))(name);
}

void* CreateMutex(void* attributes, int owner, const char* name) {
    using NativeFn = void* NFS_STDCALL(void*, int, const char*);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(CreateMutexA))(attributes, owner, name);
}

int ReleaseMutex(void* handle) {
    using NativeFn = int NFS_STDCALL(void*);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(ReleaseMutex))(handle);
}

int ReadHostVersion(void* info) {
    using NativeFn = int NFS_STDCALL(void*);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetVersionExA))(info);
}

int ProtectMemory(void* address, unsigned size, unsigned protection, unsigned* previous) {
    using NativeFn = int NFS_STDCALL(void*, unsigned, unsigned, unsigned*);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(VirtualProtect))(address, size, protection, previous);
}

CloseHandleCallback* CaptureCloseHandle() {
    return NativeImport<CloseHandleCallback>(NFS_IMPORT_AT(CloseHandle));
}


}  // namespace nfs::platform

// No-argument bridge for the naked native-EH thread entry.
extern "C" unsigned NativeThreadIdForEntry() __asm__("nfs_platform_current_thread_id");
extern "C" unsigned NativeThreadIdForEntry() {
    return nfs::platform::CurrentThreadId();
}
