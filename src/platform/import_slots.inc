// One legacy import cell per entry; renderer APIs have separate typed owners.
// For each slot: original address, native Linux cell, and MinGW IAT cell.
// The declaration hook makes the same symbols available to C++ callers.

// KERNEL32.dll
#define NFS_IMPORT_SPEC_GetPriorityClass 0x00890064, "nfs_linux_import_00890064", "__imp__GetPriorityClass@4"
NFS_DECLARE_PLATFORM_IMPORT(GetPriorityClass)
#define NFS_IMPORT_SPEC_GetCurrentThread 0x00890068, "nfs_linux_import_00890068", "__imp__GetCurrentThread@0"
NFS_DECLARE_PLATFORM_IMPORT(GetCurrentThread)
#define NFS_IMPORT_SPEC_GetCurrentProcess 0x0089006c, "nfs_linux_import_0089006c", "__imp__GetCurrentProcess@0"
NFS_DECLARE_PLATFORM_IMPORT(GetCurrentProcess)
#define NFS_IMPORT_SPEC_GetLongPathNameA 0x00890070, "nfs_linux_import_00890070", "__imp__GetLongPathNameA@12"
NFS_DECLARE_PLATFORM_IMPORT(GetLongPathNameA)
#define NFS_IMPORT_SPEC_SetErrorMode 0x00890074, "nfs_linux_import_00890074", "__imp__SetErrorMode@4"
NFS_DECLARE_PLATFORM_IMPORT(SetErrorMode)
#define NFS_IMPORT_SPEC_CloseHandle 0x00890078, "nfs_linux_import_00890078", "__imp__CloseHandle@4"
NFS_DECLARE_PLATFORM_IMPORT(CloseHandle)
#define NFS_IMPORT_SPEC_Process32Next 0x0089007c, "nfs_linux_import_0089007c", "__imp__Process32Next@8"
NFS_DECLARE_PLATFORM_IMPORT(Process32Next)
#define NFS_IMPORT_SPEC_Process32First 0x00890080, "nfs_linux_import_00890080", "__imp__Process32First@8"
NFS_DECLARE_PLATFORM_IMPORT(Process32First)
#define NFS_IMPORT_SPEC_CreateToolhelp32Snapshot 0x00890084, "nfs_linux_import_00890084", "__imp__CreateToolhelp32Snapshot@8"
NFS_DECLARE_PLATFORM_IMPORT(CreateToolhelp32Snapshot)
#define NFS_IMPORT_SPEC_CreateDirectoryA 0x00890088, "nfs_linux_import_00890088", "__imp__CreateDirectoryA@8"
NFS_DECLARE_PLATFORM_IMPORT(CreateDirectoryA)
#define NFS_IMPORT_SPEC_GetModuleHandleA 0x0089008c, "nfs_linux_import_0089008c", "__imp__GetModuleHandleA@4"
NFS_DECLARE_PLATFORM_IMPORT(GetModuleHandleA)
#define NFS_IMPORT_SPEC_FreeLibrary 0x00890090, "nfs_linux_import_00890090", "__imp__FreeLibrary@4"
NFS_DECLARE_PLATFORM_IMPORT(FreeLibrary)
#define NFS_IMPORT_SPEC_GetProcAddress 0x00890094, "nfs_linux_import_00890094", "__imp__GetProcAddress@8"
NFS_DECLARE_PLATFORM_IMPORT(GetProcAddress)
#define NFS_IMPORT_SPEC_LoadLibraryA 0x00890098, "nfs_linux_import_00890098", "__imp__LoadLibraryA@4"
NFS_DECLARE_PLATFORM_IMPORT(LoadLibraryA)
#define NFS_IMPORT_SPEC_InterlockedIncrement 0x0089009c, "nfs_linux_import_0089009c", "__imp__InterlockedIncrement@4"
NFS_DECLARE_PLATFORM_IMPORT(InterlockedIncrement)
#define NFS_IMPORT_SPEC_InterlockedDecrement 0x008900a0, "nfs_linux_import_008900a0", "__imp__InterlockedDecrement@4"
NFS_DECLARE_PLATFORM_IMPORT(InterlockedDecrement)
#define NFS_IMPORT_SPEC_GetTickCount 0x008900a4, "nfs_linux_import_008900a4", "__imp__GetTickCount@0"
NFS_DECLARE_PLATFORM_IMPORT(GetTickCount)
#define NFS_IMPORT_SPEC_IsDebuggerPresent 0x008900a8, "nfs_linux_import_008900a8", "__imp__IsDebuggerPresent@0"
NFS_DECLARE_PLATFORM_IMPORT(IsDebuggerPresent)
#define NFS_IMPORT_SPEC_RemoveDirectoryA 0x008900ac, "nfs_linux_import_008900ac", "__imp__RemoveDirectoryA@4"
NFS_DECLARE_PLATFORM_IMPORT(RemoveDirectoryA)
#define NFS_IMPORT_SPEC_GetFullPathNameA 0x008900b0, "nfs_linux_import_008900b0", "__imp__GetFullPathNameA@16"
NFS_DECLARE_PLATFORM_IMPORT(GetFullPathNameA)
#define NFS_IMPORT_SPEC_SetCurrentDirectoryA 0x008900b4, "nfs_linux_import_008900b4", "__imp__SetCurrentDirectoryA@4"
NFS_DECLARE_PLATFORM_IMPORT(SetCurrentDirectoryA)
#define NFS_IMPORT_SPEC_GetDiskFreeSpaceA 0x008900b8, "nfs_linux_import_008900b8", "__imp__GetDiskFreeSpaceA@20"
NFS_DECLARE_PLATFORM_IMPORT(GetDiskFreeSpaceA)
#define NFS_IMPORT_SPEC_FileTimeToLocalFileTime 0x008900bc, "nfs_linux_import_008900bc", "__imp__FileTimeToLocalFileTime@8"
NFS_DECLARE_PLATFORM_IMPORT(FileTimeToLocalFileTime)
#define NFS_IMPORT_SPEC_FileTimeToSystemTime 0x008900c0, "nfs_linux_import_008900c0", "__imp__FileTimeToSystemTime@8"
NFS_DECLARE_PLATFORM_IMPORT(FileTimeToSystemTime)
#define NFS_IMPORT_SPEC_ExitThread 0x008900c4, "nfs_linux_import_008900c4", "__imp__ExitThread@4"
NFS_DECLARE_PLATFORM_IMPORT(ExitThread)
#define NFS_IMPORT_SPEC_GetThreadPriority 0x008900c8, "nfs_linux_import_008900c8", "__imp__GetThreadPriority@4"
NFS_DECLARE_PLATFORM_IMPORT(GetThreadPriority)
#define NFS_IMPORT_SPEC_GetProcessAffinityMask 0x008900cc, "nfs_linux_import_008900cc", "__imp__GetProcessAffinityMask@12"
NFS_DECLARE_PLATFORM_IMPORT(GetProcessAffinityMask)
#define NFS_IMPORT_SPEC_SetPriorityClass 0x008900d0, "nfs_linux_import_008900d0", "__imp__SetPriorityClass@8"
NFS_DECLARE_PLATFORM_IMPORT(SetPriorityClass)
#define NFS_IMPORT_SPEC_SetThreadPriority 0x008900d4, "nfs_linux_import_008900d4", "__imp__SetThreadPriority@8"
NFS_DECLARE_PLATFORM_IMPORT(SetThreadPriority)
#define NFS_IMPORT_SPEC_SetProcessAffinityMask 0x008900d8, "nfs_linux_import_008900d8", "__imp__SetProcessAffinityMask@8"
NFS_DECLARE_PLATFORM_IMPORT(SetProcessAffinityMask)
#define NFS_IMPORT_SPEC_Sleep 0x008900dc, "nfs_linux_import_008900dc", "__imp__Sleep@4"
NFS_DECLARE_PLATFORM_IMPORT(Sleep)
#define NFS_IMPORT_SPEC_GetVersionExA 0x008900e0, "nfs_linux_import_008900e0", "__imp__GetVersionExA@4"
NFS_DECLARE_PLATFORM_IMPORT(GetVersionExA)
#define NFS_IMPORT_SPEC_GetLogicalDrives 0x008900e4, "nfs_linux_import_008900e4", "__imp__GetLogicalDrives@0"
NFS_DECLARE_PLATFORM_IMPORT(GetLogicalDrives)
#define NFS_IMPORT_SPEC_GetDriveTypeA 0x008900e8, "nfs_linux_import_008900e8", "__imp__GetDriveTypeA@4"
NFS_DECLARE_PLATFORM_IMPORT(GetDriveTypeA)
#define NFS_IMPORT_SPEC_GlobalMemoryStatusEx 0x008900ec, "nfs_linux_import_008900ec", "__imp__GlobalMemoryStatusEx@4"
NFS_DECLARE_PLATFORM_IMPORT(GlobalMemoryStatusEx)
#define NFS_IMPORT_SPEC_ResumeThread 0x008900f0, "nfs_linux_import_008900f0", "__imp__ResumeThread@4"
NFS_DECLARE_PLATFORM_IMPORT(ResumeThread)
#define NFS_IMPORT_SPEC_SuspendThread 0x008900f4, "nfs_linux_import_008900f4", "__imp__SuspendThread@4"
NFS_DECLARE_PLATFORM_IMPORT(SuspendThread)
#define NFS_IMPORT_SPEC_DeleteFileA 0x008900f8, "nfs_linux_import_008900f8", "__imp__DeleteFileA@4"
NFS_DECLARE_PLATFORM_IMPORT(DeleteFileA)
#define NFS_IMPORT_SPEC_MultiByteToWideChar 0x008900fc, "nfs_linux_import_008900fc", "__imp__MultiByteToWideChar@24"
NFS_DECLARE_PLATFORM_IMPORT(MultiByteToWideChar)
#define NFS_IMPORT_SPEC_FindFirstFileA 0x00890100, "nfs_linux_import_00890100", "__imp__FindFirstFileA@8"
NFS_DECLARE_PLATFORM_IMPORT(FindFirstFileA)
#define NFS_IMPORT_SPEC_FindNextFileA 0x00890104, "nfs_linux_import_00890104", "__imp__FindNextFileA@8"
NFS_DECLARE_PLATFORM_IMPORT(FindNextFileA)
#define NFS_IMPORT_SPEC_FindClose 0x00890108, "nfs_linux_import_00890108", "__imp__FindClose@4"
NFS_DECLARE_PLATFORM_IMPORT(FindClose)
#define NFS_IMPORT_SPEC_FatalAppExitA 0x0089010c, "nfs_linux_import_0089010c", "__imp__FatalAppExitA@8"
NFS_DECLARE_PLATFORM_IMPORT(FatalAppExitA)
#define NFS_IMPORT_SPEC_DebugBreak 0x00890110, "nfs_linux_import_00890110", "__imp__DebugBreak@0"
NFS_DECLARE_PLATFORM_IMPORT(DebugBreak)
#define NFS_IMPORT_SPEC_SetupComm 0x00890114, "nfs_linux_import_00890114", "__imp__SetupComm@12"
NFS_DECLARE_PLATFORM_IMPORT(SetupComm)
#define NFS_IMPORT_SPEC_SetCommTimeouts 0x00890118, "nfs_linux_import_00890118", "__imp__SetCommTimeouts@8"
NFS_DECLARE_PLATFORM_IMPORT(SetCommTimeouts)
#define NFS_IMPORT_SPEC_GetCommConfig 0x0089011c, "nfs_linux_import_0089011c", "__imp__GetCommConfig@12"
NFS_DECLARE_PLATFORM_IMPORT(GetCommConfig)
#define NFS_IMPORT_SPEC_SetCommConfig 0x00890120, "nfs_linux_import_00890120", "__imp__SetCommConfig@12"
NFS_DECLARE_PLATFORM_IMPORT(SetCommConfig)
#define NFS_IMPORT_SPEC_GetCommState 0x00890124, "nfs_linux_import_00890124", "__imp__GetCommState@8"
NFS_DECLARE_PLATFORM_IMPORT(GetCommState)
#define NFS_IMPORT_SPEC_SetCommState 0x00890128, "nfs_linux_import_00890128", "__imp__SetCommState@8"
NFS_DECLARE_PLATFORM_IMPORT(SetCommState)
#define NFS_IMPORT_SPEC_PurgeComm 0x0089012c, "nfs_linux_import_0089012c", "__imp__PurgeComm@8"
NFS_DECLARE_PLATFORM_IMPORT(PurgeComm)
#define NFS_IMPORT_SPEC_WaitForMultipleObjects 0x00890130, "nfs_linux_import_00890130", "__imp__WaitForMultipleObjects@16"
NFS_DECLARE_PLATFORM_IMPORT(WaitForMultipleObjects)
#define NFS_IMPORT_SPEC_SetCommMask 0x00890134, "nfs_linux_import_00890134", "__imp__SetCommMask@8"
NFS_DECLARE_PLATFORM_IMPORT(SetCommMask)
#define NFS_IMPORT_SPEC_GetOverlappedResult 0x00890138, "nfs_linux_import_00890138", "__imp__GetOverlappedResult@16"
NFS_DECLARE_PLATFORM_IMPORT(GetOverlappedResult)
#define NFS_IMPORT_SPEC_WaitCommEvent 0x0089013c, "nfs_linux_import_0089013c", "__imp__WaitCommEvent@12"
NFS_DECLARE_PLATFORM_IMPORT(WaitCommEvent)
#define NFS_IMPORT_SPEC_GetProcessHeap 0x00890140, "nfs_linux_import_00890140", "__imp__GetProcessHeap@0"
NFS_DECLARE_PLATFORM_IMPORT(GetProcessHeap)
#define NFS_IMPORT_SPEC_QueueUserAPC 0x00890144, "nfs_linux_import_00890144", "__imp__QueueUserAPC@12"
NFS_DECLARE_PLATFORM_IMPORT(QueueUserAPC)
#define NFS_IMPORT_SPEC_SetThreadAffinityMask 0x00890148, "nfs_linux_import_00890148", "__imp__SetThreadAffinityMask@8"
NFS_DECLARE_PLATFORM_IMPORT(SetThreadAffinityMask)
#define NFS_IMPORT_SPEC_ReleaseSemaphore 0x0089014c, "nfs_linux_import_0089014c", "__imp__ReleaseSemaphore@12"
NFS_DECLARE_PLATFORM_IMPORT(ReleaseSemaphore)
#define NFS_IMPORT_SPEC_CreateSemaphoreA 0x00890150, "nfs_linux_import_00890150", "__imp__CreateSemaphoreA@16"
NFS_DECLARE_PLATFORM_IMPORT(CreateSemaphoreA)
#define NFS_IMPORT_SPEC_ReleaseMutex 0x00890154, "nfs_linux_import_00890154", "__imp__ReleaseMutex@4"
NFS_DECLARE_PLATFORM_IMPORT(ReleaseMutex)
#define NFS_IMPORT_SPEC_CreateMutexA 0x00890158, "nfs_linux_import_00890158", "__imp__CreateMutexA@12"
NFS_DECLARE_PLATFORM_IMPORT(CreateMutexA)
#define NFS_IMPORT_SPEC_CreateThread 0x0089015c, "nfs_linux_import_0089015c", "__imp__CreateThread@24"
NFS_DECLARE_PLATFORM_IMPORT(CreateThread)
#define NFS_IMPORT_SPEC_GlobalFree 0x00890160, "nfs_linux_import_00890160", "__imp__GlobalFree@4"
NFS_DECLARE_PLATFORM_IMPORT(GlobalFree)
#define NFS_IMPORT_SPEC_GlobalAlloc 0x00890164, "nfs_linux_import_00890164", "__imp__GlobalAlloc@8"
NFS_DECLARE_PLATFORM_IMPORT(GlobalAlloc)
#define NFS_IMPORT_SPEC_GetDiskFreeSpaceExA 0x00890168, "nfs_linux_import_00890168", "__imp__GetDiskFreeSpaceExA@16"
NFS_DECLARE_PLATFORM_IMPORT(GetDiskFreeSpaceExA)
#define NFS_IMPORT_SPEC_GetFileSize 0x0089016c, "nfs_linux_import_0089016c", "__imp__GetFileSize@8"
NFS_DECLARE_PLATFORM_IMPORT(GetFileSize)
#define NFS_IMPORT_SPEC_MoveFileA 0x00890170, "nfs_linux_import_00890170", "__imp__MoveFileA@8"
NFS_DECLARE_PLATFORM_IMPORT(MoveFileA)
#define NFS_IMPORT_SPEC_GetCurrentDirectoryA 0x00890174, "nfs_linux_import_00890174", "__imp__GetCurrentDirectoryA@8"
NFS_DECLARE_PLATFORM_IMPORT(GetCurrentDirectoryA)
#define NFS_IMPORT_SPEC_ResetEvent 0x00890178, "nfs_linux_import_00890178", "__imp__ResetEvent@4"
NFS_DECLARE_PLATFORM_IMPORT(ResetEvent)
#define NFS_IMPORT_SPEC_QueryPerformanceCounter 0x0089017c, "nfs_linux_import_0089017c", "__imp__QueryPerformanceCounter@4"
NFS_DECLARE_PLATFORM_IMPORT(QueryPerformanceCounter)
#define NFS_IMPORT_SPEC_QueryPerformanceFrequency 0x00890180, "nfs_linux_import_00890180", "__imp__QueryPerformanceFrequency@4"
NFS_DECLARE_PLATFORM_IMPORT(QueryPerformanceFrequency)
#define NFS_IMPORT_SPEC_CreateProcessA 0x00890184, "nfs_linux_import_00890184", "__imp__CreateProcessA@40"
NFS_DECLARE_PLATFORM_IMPORT(CreateProcessA)
#define NFS_IMPORT_SPEC_GetLastError 0x00890188, "nfs_linux_import_00890188", "__imp__GetLastError@0"
NFS_DECLARE_PLATFORM_IMPORT(GetLastError)
#define NFS_IMPORT_SPEC_IsBadReadPtr 0x0089018c, "nfs_linux_import_0089018c", "__imp__IsBadReadPtr@8"
NFS_DECLARE_PLATFORM_IMPORT(IsBadReadPtr)
#define NFS_IMPORT_SPEC_OutputDebugStringA 0x00890190, "nfs_linux_import_00890190", "__imp__OutputDebugStringA@4"
NFS_DECLARE_PLATFORM_IMPORT(OutputDebugStringA)
#define NFS_IMPORT_SPEC_CreateEventA 0x00890194, "nfs_linux_import_00890194", "__imp__CreateEventA@16"
NFS_DECLARE_PLATFORM_IMPORT(CreateEventA)
#define NFS_IMPORT_SPEC_SetEvent 0x00890198, "nfs_linux_import_00890198", "__imp__SetEvent@4"
NFS_DECLARE_PLATFORM_IMPORT(SetEvent)
#define NFS_IMPORT_SPEC_CreateWaitableTimerA 0x0089019c, "nfs_linux_import_0089019c", "__imp__CreateWaitableTimerA@12"
NFS_DECLARE_PLATFORM_IMPORT(CreateWaitableTimerA)
#define NFS_IMPORT_SPEC_GetSystemTime 0x008901a0, "nfs_linux_import_008901a0", "__imp__GetSystemTime@4"
NFS_DECLARE_PLATFORM_IMPORT(GetSystemTime)
#define NFS_IMPORT_SPEC_RtlUnwind 0x008901a8, "nfs_linux_import_008901a8", "__imp__RtlUnwind@16"
NFS_DECLARE_PLATFORM_IMPORT(RtlUnwind)
#define NFS_IMPORT_SPEC_RaiseException 0x008901ac, "nfs_linux_import_008901ac", "__imp__RaiseException@16"
NFS_DECLARE_PLATFORM_IMPORT(RaiseException)
#define NFS_IMPORT_SPEC_IsBadWritePtr 0x008901b0, "nfs_linux_import_008901b0", "__imp__IsBadWritePtr@8"
NFS_DECLARE_PLATFORM_IMPORT(IsBadWritePtr)
#define NFS_IMPORT_SPEC_EnterCriticalSection 0x008901b8, "nfs_linux_import_008901b8", "__imp__EnterCriticalSection@4"
NFS_DECLARE_PLATFORM_IMPORT(EnterCriticalSection)
#define NFS_IMPORT_SPEC_LeaveCriticalSection 0x008901bc, "nfs_linux_import_008901bc", "__imp__LeaveCriticalSection@4"
NFS_DECLARE_PLATFORM_IMPORT(LeaveCriticalSection)
#define NFS_IMPORT_SPEC_TerminateProcess 0x008901c0, "nfs_linux_import_008901c0", "__imp__TerminateProcess@8"
NFS_DECLARE_PLATFORM_IMPORT(TerminateProcess)
#define NFS_IMPORT_SPEC_ExitProcess 0x008901c4, "nfs_linux_import_008901c4", "_nfs_exit_slot"
NFS_DECLARE_PLATFORM_IMPORT(ExitProcess)
#define NFS_IMPORT_SPEC_GetTimeZoneInformation 0x008901c8, "nfs_linux_import_008901c8", "__imp__GetTimeZoneInformation@4"
NFS_DECLARE_PLATFORM_IMPORT(GetTimeZoneInformation)
#define NFS_IMPORT_SPEC_GetSystemTimeAsFileTime 0x008901cc, "nfs_linux_import_008901cc", "__imp__GetSystemTimeAsFileTime@4"
NFS_DECLARE_PLATFORM_IMPORT(GetSystemTimeAsFileTime)
#define NFS_IMPORT_SPEC_UnhandledExceptionFilter 0x008901d0, "nfs_linux_import_008901d0", "__imp__UnhandledExceptionFilter@4"
NFS_DECLARE_PLATFORM_IMPORT(UnhandledExceptionFilter)
#define NFS_IMPORT_SPEC_GetModuleFileNameA 0x008901d4, "nfs_linux_import_008901d4", "__imp__GetModuleFileNameA@12"
NFS_DECLARE_PLATFORM_IMPORT(GetModuleFileNameA)
#define NFS_IMPORT_SPEC_WideCharToMultiByte 0x008901e4, "nfs_linux_import_008901e4", "__imp__WideCharToMultiByte@32"
NFS_DECLARE_PLATFORM_IMPORT(WideCharToMultiByte)
#define NFS_IMPORT_SPEC_SetHandleCount 0x008901ec, "nfs_linux_import_008901ec", "__imp__SetHandleCount@4"
NFS_DECLARE_PLATFORM_IMPORT(SetHandleCount)
#define NFS_IMPORT_SPEC_GetStdHandle 0x008901f0, "nfs_linux_import_008901f0", "__imp__GetStdHandle@4"
NFS_DECLARE_PLATFORM_IMPORT(GetStdHandle)
#define NFS_IMPORT_SPEC_GetFileType 0x008901f4, "nfs_linux_import_008901f4", "__imp__GetFileType@4"
NFS_DECLARE_PLATFORM_IMPORT(GetFileType)
#define NFS_IMPORT_SPEC_GetStartupInfoA 0x008901f8, "nfs_linux_import_008901f8", "__imp__GetStartupInfoA@4"
NFS_DECLARE_PLATFORM_IMPORT(GetStartupInfoA)
#define NFS_IMPORT_SPEC_DeleteCriticalSection 0x008901fc, "nfs_linux_import_008901fc", "__imp__DeleteCriticalSection@4"
NFS_DECLARE_PLATFORM_IMPORT(DeleteCriticalSection)
#define NFS_IMPORT_SPEC_TlsAlloc 0x00890200, "nfs_linux_import_00890200", "__imp__TlsAlloc@0"
NFS_DECLARE_PLATFORM_IMPORT(TlsAlloc)
#define NFS_IMPORT_SPEC_GetCurrentThreadId 0x00890204, "nfs_linux_import_00890204", "__imp__GetCurrentThreadId@0"
NFS_DECLARE_PLATFORM_IMPORT(GetCurrentThreadId)
#define NFS_IMPORT_SPEC_TlsSetValue 0x0089020c, "nfs_linux_import_0089020c", "__imp__TlsSetValue@8"
NFS_DECLARE_PLATFORM_IMPORT(TlsSetValue)
#define NFS_IMPORT_SPEC_TlsGetValue 0x00890210, "nfs_linux_import_00890210", "__imp__TlsGetValue@4"
NFS_DECLARE_PLATFORM_IMPORT(TlsGetValue)
#define NFS_IMPORT_SPEC_SetLastError 0x00890214, "nfs_linux_import_00890214", "__imp__SetLastError@4"
NFS_DECLARE_PLATFORM_IMPORT(SetLastError)
#define NFS_IMPORT_SPEC_HeapFree 0x00890220, "nfs_linux_import_00890220", "__imp__HeapFree@12"
NFS_DECLARE_PLATFORM_IMPORT(HeapFree)
#define NFS_IMPORT_SPEC_VirtualFree 0x00890224, "nfs_linux_import_00890224", "__imp__VirtualFree@12"
NFS_DECLARE_PLATFORM_IMPORT(VirtualFree)
#define NFS_IMPORT_SPEC_WriteFile 0x00890228, "nfs_linux_import_00890228", "__imp__WriteFile@20"
NFS_DECLARE_PLATFORM_IMPORT(WriteFile)
#define NFS_IMPORT_SPEC_SetUnhandledExceptionFilter 0x0089022c, "nfs_linux_import_0089022c", "__imp__SetUnhandledExceptionFilter@4"
NFS_DECLARE_PLATFORM_IMPORT(SetUnhandledExceptionFilter)
#define NFS_IMPORT_SPEC_LCMapStringA 0x00890230, "nfs_linux_import_00890230", "__imp__LCMapStringA@24"
NFS_DECLARE_PLATFORM_IMPORT(LCMapStringA)
#define NFS_IMPORT_SPEC_LCMapStringW 0x00890234, "nfs_linux_import_00890234", "__imp__LCMapStringW@24"
NFS_DECLARE_PLATFORM_IMPORT(LCMapStringW)
#define NFS_IMPORT_SPEC_HeapAlloc 0x00890238, "nfs_linux_import_00890238", "__imp__HeapAlloc@12"
NFS_DECLARE_PLATFORM_IMPORT(HeapAlloc)
#define NFS_IMPORT_SPEC_VirtualAlloc 0x00890240, "nfs_linux_import_00890240", "__imp__VirtualAlloc@16"
NFS_DECLARE_PLATFORM_IMPORT(VirtualAlloc)
#define NFS_IMPORT_SPEC_GetCPInfo 0x00890244, "nfs_linux_import_00890244", "__imp__GetCPInfo@8"
NFS_DECLARE_PLATFORM_IMPORT(GetCPInfo)
#define NFS_IMPORT_SPEC_CompareStringA 0x00890248, "nfs_linux_import_00890248", "__imp__CompareStringA@24"
NFS_DECLARE_PLATFORM_IMPORT(CompareStringA)
#define NFS_IMPORT_SPEC_CompareStringW 0x0089024c, "nfs_linux_import_0089024c", "__imp__CompareStringW@24"
NFS_DECLARE_PLATFORM_IMPORT(CompareStringW)
#define NFS_IMPORT_SPEC_ReadFile 0x00890250, "nfs_linux_import_00890250", "__imp__ReadFile@20"
NFS_DECLARE_PLATFORM_IMPORT(ReadFile)
#define NFS_IMPORT_SPEC_SetConsoleCtrlHandler 0x00890254, "nfs_linux_import_00890254", "__imp__SetConsoleCtrlHandler@8"
NFS_DECLARE_PLATFORM_IMPORT(SetConsoleCtrlHandler)
#define NFS_IMPORT_SPEC_GetACP 0x00890258, "nfs_linux_import_00890258", "__imp__GetACP@0"
NFS_DECLARE_PLATFORM_IMPORT(GetACP)
#define NFS_IMPORT_SPEC_GetOEMCP 0x0089025c, "nfs_linux_import_0089025c", "__imp__GetOEMCP@0"
NFS_DECLARE_PLATFORM_IMPORT(GetOEMCP)
#define NFS_IMPORT_SPEC_InitializeCriticalSection 0x00890260, "nfs_linux_import_00890260", "__imp__InitializeCriticalSection@4"
NFS_DECLARE_PLATFORM_IMPORT(InitializeCriticalSection)
#define NFS_IMPORT_SPEC_VirtualQuery 0x00890264, "nfs_linux_import_00890264", "__imp__VirtualQuery@12"
NFS_DECLARE_PLATFORM_IMPORT(VirtualQuery)
#define NFS_IMPORT_SPEC_InterlockedExchange 0x00890268, "nfs_linux_import_00890268", "__imp__InterlockedExchange@8"
NFS_DECLARE_PLATFORM_IMPORT(InterlockedExchange)
#define NFS_IMPORT_SPEC_IsBadCodePtr 0x0089026c, "nfs_linux_import_0089026c", "__imp__IsBadCodePtr@4"
NFS_DECLARE_PLATFORM_IMPORT(IsBadCodePtr)
#define NFS_IMPORT_SPEC_GetTimeFormatA 0x00890270, "nfs_linux_import_00890270", "__imp__GetTimeFormatA@24"
NFS_DECLARE_PLATFORM_IMPORT(GetTimeFormatA)
#define NFS_IMPORT_SPEC_GetDateFormatA 0x00890274, "nfs_linux_import_00890274", "__imp__GetDateFormatA@24"
NFS_DECLARE_PLATFORM_IMPORT(GetDateFormatA)
#define NFS_IMPORT_SPEC_GetStringTypeA 0x00890278, "nfs_linux_import_00890278", "__imp__GetStringTypeA@20"
NFS_DECLARE_PLATFORM_IMPORT(GetStringTypeA)
#define NFS_IMPORT_SPEC_GetStringTypeW 0x0089027c, "nfs_linux_import_0089027c", "__imp__GetStringTypeW@16"
NFS_DECLARE_PLATFORM_IMPORT(GetStringTypeW)
#define NFS_IMPORT_SPEC_IsValidLocale 0x00890280, "nfs_linux_import_00890280", "__imp__IsValidLocale@8"
NFS_DECLARE_PLATFORM_IMPORT(IsValidLocale)
#define NFS_IMPORT_SPEC_IsValidCodePage 0x00890284, "nfs_linux_import_00890284", "__imp__IsValidCodePage@4"
NFS_DECLARE_PLATFORM_IMPORT(IsValidCodePage)
#define NFS_IMPORT_SPEC_GetLocaleInfoA 0x00890288, "nfs_linux_import_00890288", "__imp__GetLocaleInfoA@16"
NFS_DECLARE_PLATFORM_IMPORT(GetLocaleInfoA)
#define NFS_IMPORT_SPEC_EnumSystemLocalesA 0x0089028c, "nfs_linux_import_0089028c", "__imp__EnumSystemLocalesA@8"
NFS_DECLARE_PLATFORM_IMPORT(EnumSystemLocalesA)
#define NFS_IMPORT_SPEC_GetUserDefaultLCID 0x00890290, "nfs_linux_import_00890290", "__imp__GetUserDefaultLCID@0"
NFS_DECLARE_PLATFORM_IMPORT(GetUserDefaultLCID)
#define NFS_IMPORT_SPEC_VirtualProtect 0x00890294, "nfs_linux_import_00890294", "__imp__VirtualProtect@16"
NFS_DECLARE_PLATFORM_IMPORT(VirtualProtect)
#define NFS_IMPORT_SPEC_GetSystemInfo 0x00890298, "nfs_linux_import_00890298", "__imp__GetSystemInfo@4"
NFS_DECLARE_PLATFORM_IMPORT(GetSystemInfo)
#define NFS_IMPORT_SPEC_SetFilePointer 0x0089029c, "nfs_linux_import_0089029c", "__imp__SetFilePointer@16"
NFS_DECLARE_PLATFORM_IMPORT(SetFilePointer)
#define NFS_IMPORT_SPEC_GetCurrentProcessId 0x008902a0, "nfs_linux_import_008902a0", "__imp__GetCurrentProcessId@0"
NFS_DECLARE_PLATFORM_IMPORT(GetCurrentProcessId)
#define NFS_IMPORT_SPEC_FlushFileBuffers 0x008902a4, "nfs_linux_import_008902a4", "__imp__FlushFileBuffers@4"
NFS_DECLARE_PLATFORM_IMPORT(FlushFileBuffers)
#define NFS_IMPORT_SPEC_SetStdHandle 0x008902a8, "nfs_linux_import_008902a8", "__imp__SetStdHandle@8"
NFS_DECLARE_PLATFORM_IMPORT(SetStdHandle)
#define NFS_IMPORT_SPEC_CreateFileA 0x008902ac, "nfs_linux_import_008902ac", "__imp__CreateFileA@28"
NFS_DECLARE_PLATFORM_IMPORT(CreateFileA)
#define NFS_IMPORT_SPEC_SetEndOfFile 0x008902b0, "nfs_linux_import_008902b0", "__imp__SetEndOfFile@4"
NFS_DECLARE_PLATFORM_IMPORT(SetEndOfFile)
#define NFS_IMPORT_SPEC_GetLocaleInfoW 0x008902b4, "nfs_linux_import_008902b4", "__imp__GetLocaleInfoW@16"
NFS_DECLARE_PLATFORM_IMPORT(GetLocaleInfoW)
#define NFS_IMPORT_SPEC_SetEnvironmentVariableA 0x008902b8, "nfs_linux_import_008902b8", "__imp__SetEnvironmentVariableA@8"
NFS_DECLARE_PLATFORM_IMPORT(SetEnvironmentVariableA)
#define NFS_IMPORT_SPEC_DuplicateHandle 0x008902bc, "nfs_linux_import_008902bc", "__imp__DuplicateHandle@28"
NFS_DECLARE_PLATFORM_IMPORT(DuplicateHandle)
#define NFS_IMPORT_SPEC_TerminateThread 0x008902c0, "nfs_linux_import_008902c0", "__imp__TerminateThread@8"
NFS_DECLARE_PLATFORM_IMPORT(TerminateThread)
#define NFS_IMPORT_SPEC_SleepEx 0x008902c4, "nfs_linux_import_008902c4", "__imp__SleepEx@8"
NFS_DECLARE_PLATFORM_IMPORT(SleepEx)
#define NFS_IMPORT_SPEC_GetExitCodeThread 0x008902c8, "nfs_linux_import_008902c8", "__imp__GetExitCodeThread@8"
NFS_DECLARE_PLATFORM_IMPORT(GetExitCodeThread)
#define NFS_IMPORT_SPEC_SetWaitableTimer 0x008902cc, "nfs_linux_import_008902cc", "__imp__SetWaitableTimer@24"
NFS_DECLARE_PLATFORM_IMPORT(SetWaitableTimer)
#define NFS_IMPORT_SPEC_WaitForSingleObject 0x008902d0, "nfs_linux_import_008902d0", "__imp__WaitForSingleObject@8"
NFS_DECLARE_PLATFORM_IMPORT(WaitForSingleObject)
#define NFS_IMPORT_SPEC_SystemTimeToFileTime 0x008902d4, "nfs_linux_import_008902d4", "__imp__SystemTimeToFileTime@8"
NFS_DECLARE_PLATFORM_IMPORT(SystemTimeToFileTime)

// DINPUT8.dll
#define NFS_IMPORT_SPEC_DirectInput8Create 0x0089001c, "nfs_linux_import_0089001c", "__imp__DirectInput8Create@20"
NFS_DECLARE_PLATFORM_IMPORT(DirectInput8Create)

// USER32.dll
#define NFS_IMPORT_SPEC_SetWindowPos 0x0089031c, "nfs_linux_import_0089031c", "__imp__SetWindowPos@28"
NFS_DECLARE_PLATFORM_IMPORT(SetWindowPos)
#define NFS_IMPORT_SPEC_SetWindowLongA 0x00890320, "nfs_linux_import_00890320", "__imp__SetWindowLongA@12"
NFS_DECLARE_PLATFORM_IMPORT(SetWindowLongA)
#define NFS_IMPORT_SPEC_BeginPaint 0x00890324, "nfs_linux_import_00890324", "__imp__BeginPaint@8"
NFS_DECLARE_PLATFORM_IMPORT(BeginPaint)
#define NFS_IMPORT_SPEC_EndPaint 0x00890328, "nfs_linux_import_00890328", "__imp__EndPaint@8"
NFS_DECLARE_PLATFORM_IMPORT(EndPaint)
#define NFS_IMPORT_SPEC_PostMessageA 0x0089032c, "nfs_linux_import_0089032c", "__imp__PostMessageA@16"
NFS_DECLARE_PLATFORM_IMPORT(PostMessageA)
#define NFS_IMPORT_SPEC_IsIconic 0x00890330, "nfs_linux_import_00890330", "__imp__IsIconic@4"
NFS_DECLARE_PLATFORM_IMPORT(IsIconic)
#define NFS_IMPORT_SPEC_PostQuitMessage 0x00890334, "nfs_linux_import_00890334", "__imp__PostQuitMessage@4"
NFS_DECLARE_PLATFORM_IMPORT(PostQuitMessage)
#define NFS_IMPORT_SPEC_SetCapture 0x00890338, "nfs_linux_import_00890338", "__imp__SetCapture@4"
NFS_DECLARE_PLATFORM_IMPORT(SetCapture)
#define NFS_IMPORT_SPEC_ReleaseCapture 0x0089033c, "nfs_linux_import_0089033c", "__imp__ReleaseCapture@0"
NFS_DECLARE_PLATFORM_IMPORT(ReleaseCapture)
#define NFS_IMPORT_SPEC_DefWindowProcA 0x00890340, "nfs_linux_import_00890340", "__imp__DefWindowProcA@16"
NFS_DECLARE_PLATFORM_IMPORT(DefWindowProcA)
#define NFS_IMPORT_SPEC_wvsprintfA 0x00890344, "nfs_linux_import_00890344", "__imp__wvsprintfA@12"
NFS_DECLARE_PLATFORM_IMPORT(wvsprintfA)
#define NFS_IMPORT_SPEC_GetCursorPos 0x00890348, "nfs_linux_import_00890348", "__imp__GetCursorPos@4"
NFS_DECLARE_PLATFORM_IMPORT(GetCursorPos)
#define NFS_IMPORT_SPEC_PeekMessageA 0x0089034c, "nfs_linux_import_0089034c", "__imp__PeekMessageA@20"
NFS_DECLARE_PLATFORM_IMPORT(PeekMessageA)
#define NFS_IMPORT_SPEC_ShowCursor 0x00890350, "nfs_linux_import_00890350", "__imp__ShowCursor@4"
NFS_DECLARE_PLATFORM_IMPORT(ShowCursor)
#define NFS_IMPORT_SPEC_GetMessageA 0x00890354, "nfs_linux_import_00890354", "__imp__GetMessageA@16"
NFS_DECLARE_PLATFORM_IMPORT(GetMessageA)
#define NFS_IMPORT_SPEC_TranslateMessage 0x00890358, "nfs_linux_import_00890358", "__imp__TranslateMessage@4"
NFS_DECLARE_PLATFORM_IMPORT(TranslateMessage)
#define NFS_IMPORT_SPEC_DispatchMessageA 0x0089035c, "nfs_linux_import_0089035c", "__imp__DispatchMessageA@4"
NFS_DECLARE_PLATFORM_IMPORT(DispatchMessageA)
#define NFS_IMPORT_SPEC_GetKeyState 0x00890360, "nfs_linux_import_00890360", "__imp__GetKeyState@4"
NFS_DECLARE_PLATFORM_IMPORT(GetKeyState)
#define NFS_IMPORT_SPEC_MapVirtualKeyExA 0x00890364, "nfs_linux_import_00890364", "__imp__MapVirtualKeyExA@12"
NFS_DECLARE_PLATFORM_IMPORT(MapVirtualKeyExA)
#define NFS_IMPORT_SPEC_GetKeyboardLayout 0x00890368, "nfs_linux_import_00890368", "__imp__GetKeyboardLayout@4"
NFS_DECLARE_PLATFORM_IMPORT(GetKeyboardLayout)
#define NFS_IMPORT_SPEC_GetDesktopWindow 0x0089036c, "nfs_linux_import_0089036c", "__imp__GetDesktopWindow@0"
NFS_DECLARE_PLATFORM_IMPORT(GetDesktopWindow)
#define NFS_IMPORT_SPEC_GetForegroundWindow 0x00890370, "nfs_linux_import_00890370", "__imp__GetForegroundWindow@0"
NFS_DECLARE_PLATFORM_IMPORT(GetForegroundWindow)
#define NFS_IMPORT_SPEC_wsprintfA 0x00890374, "nfs_linux_import_00890374", "__imp__wsprintfA"
NFS_DECLARE_PLATFORM_IMPORT(wsprintfA)
#define NFS_IMPORT_SPEC_PostThreadMessageA 0x00890378, "nfs_linux_import_00890378", "__imp__PostThreadMessageA@16"
NFS_DECLARE_PLATFORM_IMPORT(PostThreadMessageA)
#define NFS_IMPORT_SPEC_SendInput 0x0089037c, "nfs_linux_import_0089037c", "__imp__SendInput@12"
NFS_DECLARE_PLATFORM_IMPORT(SendInput)
#define NFS_IMPORT_SPEC_LoadIconA 0x00890380, "nfs_linux_import_00890380", "__imp__LoadIconA@8"
NFS_DECLARE_PLATFORM_IMPORT(LoadIconA)
#define NFS_IMPORT_SPEC_LoadCursorA 0x00890384, "nfs_linux_import_00890384", "__imp__LoadCursorA@8"
NFS_DECLARE_PLATFORM_IMPORT(LoadCursorA)
#define NFS_IMPORT_SPEC_RegisterClassExA 0x00890388, "nfs_linux_import_00890388", "__imp__RegisterClassExA@4"
NFS_DECLARE_PLATFORM_IMPORT(RegisterClassExA)
#define NFS_IMPORT_SPEC_GetWindowRect 0x0089038c, "nfs_linux_import_0089038c", "__imp__GetWindowRect@8"
NFS_DECLARE_PLATFORM_IMPORT(GetWindowRect)
#define NFS_IMPORT_SPEC_GetClientRect 0x00890390, "nfs_linux_import_00890390", "__imp__GetClientRect@8"
NFS_DECLARE_PLATFORM_IMPORT(GetClientRect)
#define NFS_IMPORT_SPEC_MapVirtualKeyA 0x00890394, "nfs_linux_import_00890394", "__imp__MapVirtualKeyA@8"
NFS_DECLARE_PLATFORM_IMPORT(MapVirtualKeyA)
#define NFS_IMPORT_SPEC_ToUnicode 0x00890398, "nfs_linux_import_00890398", "__imp__ToUnicode@24"
NFS_DECLARE_PLATFORM_IMPORT(ToUnicode)
#define NFS_IMPORT_SPEC_MessageBoxA 0x0089039c, "nfs_linux_import_0089039c", "__imp__MessageBoxA@16"
NFS_DECLARE_PLATFORM_IMPORT(MessageBoxA)
#define NFS_IMPORT_SPEC_AdjustWindowRect 0x008903a0, "nfs_linux_import_008903a0", "__imp__AdjustWindowRect@12"
NFS_DECLARE_PLATFORM_IMPORT(AdjustWindowRect)
#define NFS_IMPORT_SPEC_CreateWindowExA 0x008903a4, "nfs_linux_import_008903a4", "__imp__CreateWindowExA@48"
NFS_DECLARE_PLATFORM_IMPORT(CreateWindowExA)
#define NFS_IMPORT_SPEC_UpdateWindow 0x008903a8, "nfs_linux_import_008903a8", "__imp__UpdateWindow@4"
NFS_DECLARE_PLATFORM_IMPORT(UpdateWindow)
#define NFS_IMPORT_SPEC_SetCursor 0x008903ac, "nfs_linux_import_008903ac", "__imp__SetCursor@4"
NFS_DECLARE_PLATFORM_IMPORT(SetCursor)
#define NFS_IMPORT_SPEC_SetFocus 0x008903b0, "nfs_linux_import_008903b0", "__imp__SetFocus@4"
NFS_DECLARE_PLATFORM_IMPORT(SetFocus)
#define NFS_IMPORT_SPEC_SetForegroundWindow 0x008903b4, "nfs_linux_import_008903b4", "__imp__SetForegroundWindow@4"
NFS_DECLARE_PLATFORM_IMPORT(SetForegroundWindow)
#define NFS_IMPORT_SPEC_ShowWindow 0x008903b8, "nfs_linux_import_008903b8", "__imp__ShowWindow@8"
NFS_DECLARE_PLATFORM_IMPORT(ShowWindow)
#define NFS_IMPORT_SPEC_DestroyWindow 0x008903bc, "nfs_linux_import_008903bc", "__imp__DestroyWindow@4"
NFS_DECLARE_PLATFORM_IMPORT(DestroyWindow)

// ADVAPI32.dll
#define NFS_IMPORT_SPEC_RegCreateKeyA 0x00890000, "nfs_linux_import_00890000", "__imp__RegCreateKeyA@12"
NFS_DECLARE_PLATFORM_IMPORT(RegCreateKeyA)
#define NFS_IMPORT_SPEC_RegOpenKeyExA 0x00890004, "nfs_linux_import_00890004", "__imp__RegOpenKeyExA@20"
NFS_DECLARE_PLATFORM_IMPORT(RegOpenKeyExA)
#define NFS_IMPORT_SPEC_RegCloseKey 0x00890008, "nfs_linux_import_00890008", "__imp__RegCloseKey@4"
NFS_DECLARE_PLATFORM_IMPORT(RegCloseKey)
#define NFS_IMPORT_SPEC_RegSetValueExA 0x0089000c, "nfs_linux_import_0089000c", "__imp__RegSetValueExA@24"
NFS_DECLARE_PLATFORM_IMPORT(RegSetValueExA)
#define NFS_IMPORT_SPEC_RegQueryValueExA 0x00890010, "nfs_linux_import_00890010", "__imp__RegQueryValueExA@24"
NFS_DECLARE_PLATFORM_IMPORT(RegQueryValueExA)
#define NFS_IMPORT_SPEC_RegOpenKeyA 0x00890014, "nfs_linux_import_00890014", "__imp__RegOpenKeyA@12"
NFS_DECLARE_PLATFORM_IMPORT(RegOpenKeyA)

// SHFOLDER.dll
#define NFS_IMPORT_SPEC_SHGetFolderPathA 0x008902ec, "nfs_linux_import_008902ec", "__imp__SHGetFolderPathA@20"
NFS_DECLARE_PLATFORM_IMPORT(SHGetFolderPathA)

// SHELL32.dll
#define NFS_IMPORT_SPEC_ShellExecuteA 0x008902e4, "nfs_linux_import_008902e4", "__imp__ShellExecuteA@24"
NFS_DECLARE_PLATFORM_IMPORT(ShellExecuteA)

// DSOUND.dll
#define NFS_IMPORT_SPEC_DirectSoundCaptureCreate 0x00890024, "nfs_linux_import_00890024", "__imp__DirectSoundCaptureCreate@12"
NFS_DECLARE_PLATFORM_IMPORT(DirectSoundCaptureCreate)
#define NFS_IMPORT_SPEC_DirectSoundCreate 0x00890028, "nfs_linux_import_00890028", "__imp__DirectSoundCreate@12"
NFS_DECLARE_PLATFORM_IMPORT(DirectSoundCreate)

// WINMM.dll
#define NFS_IMPORT_SPEC_waveOutGetDevCapsA 0x008903c4, "nfs_linux_import_008903c4", "__imp__waveOutGetDevCapsA@12"
NFS_DECLARE_PLATFORM_IMPORT(waveOutGetDevCapsA)
#define NFS_IMPORT_SPEC_waveOutGetNumDevs 0x008903c8, "nfs_linux_import_008903c8", "__imp__waveOutGetNumDevs@0"
NFS_DECLARE_PLATFORM_IMPORT(waveOutGetNumDevs)
#define NFS_IMPORT_SPEC_waveOutWrite 0x008903cc, "nfs_linux_import_008903cc", "__imp__waveOutWrite@12"
NFS_DECLARE_PLATFORM_IMPORT(waveOutWrite)
#define NFS_IMPORT_SPEC_waveOutGetPosition 0x008903d0, "nfs_linux_import_008903d0", "__imp__waveOutGetPosition@12"
NFS_DECLARE_PLATFORM_IMPORT(waveOutGetPosition)
#define NFS_IMPORT_SPEC_waveOutSetVolume 0x008903d4, "nfs_linux_import_008903d4", "__imp__waveOutSetVolume@8"
NFS_DECLARE_PLATFORM_IMPORT(waveOutSetVolume)
#define NFS_IMPORT_SPEC_waveInStart 0x008903d8, "nfs_linux_import_008903d8", "__imp__waveInStart@4"
NFS_DECLARE_PLATFORM_IMPORT(waveInStart)
#define NFS_IMPORT_SPEC_waveInAddBuffer 0x008903dc, "nfs_linux_import_008903dc", "__imp__waveInAddBuffer@12"
NFS_DECLARE_PLATFORM_IMPORT(waveInAddBuffer)
#define NFS_IMPORT_SPEC_waveInGetPosition 0x008903e0, "nfs_linux_import_008903e0", "__imp__waveInGetPosition@12"
NFS_DECLARE_PLATFORM_IMPORT(waveInGetPosition)
#define NFS_IMPORT_SPEC_timeEndPeriod 0x008903e4, "nfs_linux_import_008903e4", "__imp__timeEndPeriod@4"
NFS_DECLARE_PLATFORM_IMPORT(timeEndPeriod)
#define NFS_IMPORT_SPEC_timeGetTime 0x008903e8, "nfs_linux_import_008903e8", "__imp__timeGetTime@0"
NFS_DECLARE_PLATFORM_IMPORT(timeGetTime)
#define NFS_IMPORT_SPEC_timeBeginPeriod 0x008903ec, "nfs_linux_import_008903ec", "__imp__timeBeginPeriod@4"
NFS_DECLARE_PLATFORM_IMPORT(timeBeginPeriod)
#define NFS_IMPORT_SPEC_waveOutReset 0x008903f0, "nfs_linux_import_008903f0", "__imp__waveOutReset@4"
NFS_DECLARE_PLATFORM_IMPORT(waveOutReset)
#define NFS_IMPORT_SPEC_waveOutOpen 0x008903f4, "nfs_linux_import_008903f4", "__imp__waveOutOpen@24"
NFS_DECLARE_PLATFORM_IMPORT(waveOutOpen)
#define NFS_IMPORT_SPEC_waveOutClose 0x008903f8, "nfs_linux_import_008903f8", "__imp__waveOutClose@4"
NFS_DECLARE_PLATFORM_IMPORT(waveOutClose)
#define NFS_IMPORT_SPEC_waveInStop 0x008903fc, "nfs_linux_import_008903fc", "__imp__waveInStop@4"
NFS_DECLARE_PLATFORM_IMPORT(waveInStop)
#define NFS_IMPORT_SPEC_waveInGetNumDevs 0x00890400, "nfs_linux_import_00890400", "__imp__waveInGetNumDevs@0"
NFS_DECLARE_PLATFORM_IMPORT(waveInGetNumDevs)
#define NFS_IMPORT_SPEC_waveInGetDevCapsA 0x00890404, "nfs_linux_import_00890404", "__imp__waveInGetDevCapsA@12"
NFS_DECLARE_PLATFORM_IMPORT(waveInGetDevCapsA)
#define NFS_IMPORT_SPEC_waveInReset 0x00890408, "nfs_linux_import_00890408", "__imp__waveInReset@4"
NFS_DECLARE_PLATFORM_IMPORT(waveInReset)
#define NFS_IMPORT_SPEC_waveInOpen 0x0089040c, "nfs_linux_import_0089040c", "__imp__waveInOpen@24"
NFS_DECLARE_PLATFORM_IMPORT(waveInOpen)
#define NFS_IMPORT_SPEC_waveInClose 0x00890410, "nfs_linux_import_00890410", "__imp__waveInClose@4"
NFS_DECLARE_PLATFORM_IMPORT(waveInClose)
#define NFS_IMPORT_SPEC_waveInUnprepareHeader 0x00890414, "nfs_linux_import_00890414", "__imp__waveInUnprepareHeader@12"
NFS_DECLARE_PLATFORM_IMPORT(waveInUnprepareHeader)
#define NFS_IMPORT_SPEC_waveOutUnprepareHeader 0x00890418, "nfs_linux_import_00890418", "__imp__waveOutUnprepareHeader@12"
NFS_DECLARE_PLATFORM_IMPORT(waveOutUnprepareHeader)
#define NFS_IMPORT_SPEC_waveInPrepareHeader 0x0089041c, "nfs_linux_import_0089041c", "__imp__waveInPrepareHeader@12"
NFS_DECLARE_PLATFORM_IMPORT(waveInPrepareHeader)
#define NFS_IMPORT_SPEC_waveOutPrepareHeader 0x00890420, "nfs_linux_import_00890420", "__imp__waveOutPrepareHeader@12"
NFS_DECLARE_PLATFORM_IMPORT(waveOutPrepareHeader)

// GDI32.dll
#define NFS_IMPORT_SPEC_ExtTextOutA 0x00890030, "nfs_linux_import_00890030", "__imp__ExtTextOutA@32"
NFS_DECLARE_PLATFORM_IMPORT(ExtTextOutA)
#define NFS_IMPORT_SPEC_BitBlt 0x00890034, "nfs_linux_import_00890034", "__imp__BitBlt@36"
NFS_DECLARE_PLATFORM_IMPORT(BitBlt)
#define NFS_IMPORT_SPEC_GetPixel 0x00890038, "nfs_linux_import_00890038", "__imp__GetPixel@12"
NFS_DECLARE_PLATFORM_IMPORT(GetPixel)
#define NFS_IMPORT_SPEC_DeleteObject 0x0089003c, "nfs_linux_import_0089003c", "__imp__DeleteObject@4"
NFS_DECLARE_PLATFORM_IMPORT(DeleteObject)
#define NFS_IMPORT_SPEC_DeleteDC 0x00890040, "nfs_linux_import_00890040", "__imp__DeleteDC@4"
NFS_DECLARE_PLATFORM_IMPORT(DeleteDC)
#define NFS_IMPORT_SPEC_SetBkMode 0x00890044, "nfs_linux_import_00890044", "__imp__SetBkMode@8"
NFS_DECLARE_PLATFORM_IMPORT(SetBkMode)
#define NFS_IMPORT_SPEC_SetBkColor 0x00890048, "nfs_linux_import_00890048", "__imp__SetBkColor@8"
NFS_DECLARE_PLATFORM_IMPORT(SetBkColor)
#define NFS_IMPORT_SPEC_SetTextColor 0x0089004c, "nfs_linux_import_0089004c", "__imp__SetTextColor@8"
NFS_DECLARE_PLATFORM_IMPORT(SetTextColor)
#define NFS_IMPORT_SPEC_CreateFontA 0x00890050, "nfs_linux_import_00890050", "__imp__CreateFontA@56"
NFS_DECLARE_PLATFORM_IMPORT(CreateFontA)
#define NFS_IMPORT_SPEC_CreateBitmap 0x00890054, "nfs_linux_import_00890054", "__imp__CreateBitmap@20"
NFS_DECLARE_PLATFORM_IMPORT(CreateBitmap)
#define NFS_IMPORT_SPEC_SelectObject 0x00890058, "nfs_linux_import_00890058", "__imp__SelectObject@8"
NFS_DECLARE_PLATFORM_IMPORT(SelectObject)
#define NFS_IMPORT_SPEC_CreateCompatibleDC 0x0089005c, "nfs_linux_import_0089005c", "__imp__CreateCompatibleDC@4"
NFS_DECLARE_PLATFORM_IMPORT(CreateCompatibleDC)

// TAPI32.dll
#define NFS_IMPORT_SPEC_lineGetDevCaps 0x008902f4, "nfs_linux_import_008902f4", "__imp__lineGetDevCaps@20"
NFS_DECLARE_PLATFORM_IMPORT(lineGetDevCaps)
#define NFS_IMPORT_SPEC_lineShutdown 0x008902f8, "nfs_linux_import_008902f8", "__imp__lineShutdown@4"
NFS_DECLARE_PLATFORM_IMPORT(lineShutdown)
#define NFS_IMPORT_SPEC_lineInitialize 0x008902fc, "nfs_linux_import_008902fc", "__imp__lineInitialize@20"
NFS_DECLARE_PLATFORM_IMPORT(lineInitialize)
#define NFS_IMPORT_SPEC_lineAnswer 0x00890300, "nfs_linux_import_00890300", "__imp__lineAnswer@12"
NFS_DECLARE_PLATFORM_IMPORT(lineAnswer)
#define NFS_IMPORT_SPEC_lineMakeCall 0x00890304, "nfs_linux_import_00890304", "__imp__lineMakeCall@20"
NFS_DECLARE_PLATFORM_IMPORT(lineMakeCall)
#define NFS_IMPORT_SPEC_lineGetID 0x00890308, "nfs_linux_import_00890308", "__imp__lineGetID@24"
NFS_DECLARE_PLATFORM_IMPORT(lineGetID)
#define NFS_IMPORT_SPEC_lineClose 0x0089030c, "nfs_linux_import_0089030c", "__imp__lineClose@4"
NFS_DECLARE_PLATFORM_IMPORT(lineClose)
#define NFS_IMPORT_SPEC_lineNegotiateAPIVersion 0x00890310, "nfs_linux_import_00890310", "__imp__lineNegotiateAPIVersion@24"
NFS_DECLARE_PLATFORM_IMPORT(lineNegotiateAPIVersion)
#define NFS_IMPORT_SPEC_lineOpen 0x00890314, "nfs_linux_import_00890314", "__imp__lineOpen@36"
NFS_DECLARE_PLATFORM_IMPORT(lineOpen)

// NETAPI32.dll
#define NFS_IMPORT_SPEC_Netbios 0x008902dc, "nfs_linux_import_008902dc", "__imp__Netbios@4"
NFS_DECLARE_PLATFORM_IMPORT(Netbios)

// WS2_32.dll
#define NFS_IMPORT_SPEC_shutdown 0x00890428, "nfs_linux_import_00890428", "__imp__shutdown@8"
NFS_DECLARE_PLATFORM_IMPORT(shutdown)
#define NFS_IMPORT_SPEC_WSASetEvent 0x0089042c, "nfs_linux_import_0089042c", "__imp__WSASetEvent@4"
NFS_DECLARE_PLATFORM_IMPORT(WSASetEvent)
#define NFS_IMPORT_SPEC_bind 0x00890430, "nfs_linux_import_00890430", "__imp__bind@12"
NFS_DECLARE_PLATFORM_IMPORT(bind)
#define NFS_IMPORT_SPEC_connect 0x00890434, "nfs_linux_import_00890434", "__imp__connect@12"
NFS_DECLARE_PLATFORM_IMPORT(connect)
#define NFS_IMPORT_SPEC_listen 0x00890438, "nfs_linux_import_00890438", "__imp__listen@8"
NFS_DECLARE_PLATFORM_IMPORT(listen)
#define NFS_IMPORT_SPEC_accept 0x0089043c, "nfs_linux_import_0089043c", "__imp__accept@12"
NFS_DECLARE_PLATFORM_IMPORT(accept)
#define NFS_IMPORT_SPEC_sendto 0x00890440, "nfs_linux_import_00890440", "__imp__sendto@24"
NFS_DECLARE_PLATFORM_IMPORT(sendto)
#define NFS_IMPORT_SPEC_send 0x00890444, "nfs_linux_import_00890444", "__imp__send@16"
NFS_DECLARE_PLATFORM_IMPORT(send)
#define NFS_IMPORT_SPEC_recv 0x00890448, "nfs_linux_import_00890448", "__imp__recv@16"
NFS_DECLARE_PLATFORM_IMPORT(recv)
#define NFS_IMPORT_SPEC_recvfrom 0x0089044c, "nfs_linux_import_0089044c", "__imp__recvfrom@24"
NFS_DECLARE_PLATFORM_IMPORT(recvfrom)
#define NFS_IMPORT_SPEC_select 0x00890450, "nfs_linux_import_00890450", "__imp__select@20"
NFS_DECLARE_PLATFORM_IMPORT(select)
#define NFS_IMPORT_SPEC_getpeername 0x00890454, "nfs_linux_import_00890454", "__imp__getpeername@12"
NFS_DECLARE_PLATFORM_IMPORT(getpeername)
#define NFS_IMPORT_SPEC_getsockname 0x00890458, "nfs_linux_import_00890458", "__imp__getsockname@12"
NFS_DECLARE_PLATFORM_IMPORT(getsockname)
#define NFS_IMPORT_SPEC_gethostbyname 0x0089045c, "nfs_linux_import_0089045c", "__imp__gethostbyname@4"
NFS_DECLARE_PLATFORM_IMPORT(gethostbyname)
#define NFS_IMPORT_SPEC_gethostname 0x00890460, "nfs_linux_import_00890460", "__imp__gethostname@8"
NFS_DECLARE_PLATFORM_IMPORT(gethostname)
#define NFS_IMPORT_SPEC_WSAIoctl 0x00890464, "nfs_linux_import_00890464", "__imp__WSAIoctl@36"
NFS_DECLARE_PLATFORM_IMPORT(WSAIoctl)
#define NFS_IMPORT_SPEC_WSACleanup 0x00890468, "nfs_linux_import_00890468", "__imp__WSACleanup@0"
NFS_DECLARE_PLATFORM_IMPORT(WSACleanup)
#define NFS_IMPORT_SPEC_getsockopt 0x0089046c, "nfs_linux_import_0089046c", "__imp__getsockopt@20"
NFS_DECLARE_PLATFORM_IMPORT(getsockopt)
#define NFS_IMPORT_SPEC_WSAGetLastError 0x00890470, "nfs_linux_import_00890470", "__imp__WSAGetLastError@0"
NFS_DECLARE_PLATFORM_IMPORT(WSAGetLastError)
#define NFS_IMPORT_SPEC_WSACreateEvent 0x00890474, "nfs_linux_import_00890474", "__imp__WSACreateEvent@0"
NFS_DECLARE_PLATFORM_IMPORT(WSACreateEvent)
#define NFS_IMPORT_SPEC_setsockopt 0x00890478, "nfs_linux_import_00890478", "__imp__setsockopt@20"
NFS_DECLARE_PLATFORM_IMPORT(setsockopt)
#define NFS_IMPORT_SPEC_socket 0x0089047c, "nfs_linux_import_0089047c", "__imp__socket@12"
NFS_DECLARE_PLATFORM_IMPORT(socket)
#define NFS_IMPORT_SPEC_WSACloseEvent 0x00890480, "nfs_linux_import_00890480", "__imp__WSACloseEvent@4"
NFS_DECLARE_PLATFORM_IMPORT(WSACloseEvent)
#define NFS_IMPORT_SPEC_ioctlsocket 0x00890484, "nfs_linux_import_00890484", "__imp__ioctlsocket@12"
NFS_DECLARE_PLATFORM_IMPORT(ioctlsocket)
#define NFS_IMPORT_SPEC_WSARecv 0x00890488, "nfs_linux_import_00890488", "__imp__WSARecv@28"
NFS_DECLARE_PLATFORM_IMPORT(WSARecv)
#define NFS_IMPORT_SPEC_WSARecvFrom 0x0089048c, "nfs_linux_import_0089048c", "__imp__WSARecvFrom@36"
NFS_DECLARE_PLATFORM_IMPORT(WSARecvFrom)
#define NFS_IMPORT_SPEC_closesocket 0x00890490, "nfs_linux_import_00890490", "__imp__closesocket@4"
NFS_DECLARE_PLATFORM_IMPORT(closesocket)
#define NFS_IMPORT_SPEC_WSAStartup 0x00890494, "nfs_linux_import_00890494", "__imp__WSAStartup@8"
NFS_DECLARE_PLATFORM_IMPORT(WSAStartup)
#define NFS_IMPORT_SPEC_WSAGetOverlappedResult 0x00890498, "nfs_linux_import_00890498", "__imp__WSAGetOverlappedResult@20"
NFS_DECLARE_PLATFORM_IMPORT(WSAGetOverlappedResult)
#define NFS_IMPORT_SPEC_WSAWaitForMultipleEvents 0x0089049c, "nfs_linux_import_0089049c", "__imp__WSAWaitForMultipleEvents@20"
NFS_DECLARE_PLATFORM_IMPORT(WSAWaitForMultipleEvents)
#define NFS_IMPORT_SPEC_WSAResetEvent 0x008904a0, "nfs_linux_import_008904a0", "__imp__WSAResetEvent@4"
NFS_DECLARE_PLATFORM_IMPORT(WSAResetEvent)
