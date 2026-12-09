#pragma once

#define NFS_ENTER_NATIVE_CXX_UNWIND_SYMBOL "nfs_enter_native_cxx_unwind"
#define NFS_LEAVE_NATIVE_CXX_UNWIND_SYMBOL "nfs_leave_native_cxx_unwind"
#define NFS_REJECT_CXX_UNWIND_FAULT_SYMBOL "nfs_reject_cxx_unwind_fault"
#define NFS_TERMINATE_CXX_PROCESS_SYMBOL "nfs_terminate_cxx_process"
#define NFS_CXX_UNWIND_INCONSISTENCY_SYMBOL "nfs_cxx_unwind_inconsistency"

namespace nfs::runtime {

// Owns the process unhandled-filter chain and the calling-thread CRT callbacks.
// Unknown ThreadRecord fields remain outside this service's layout contract.
class ThreadExceptionHandlers {
public:
    // The native frame owns these two scratch pointer slots.
    static unsigned EnterNativeUnwind(volatile unsigned* volatile* counterHome)
        __asm__(NFS_ENTER_NATIVE_CXX_UNWIND_SYMBOL);
    static const volatile void* LeaveNativeUnwind(
        volatile unsigned* volatile* counterHome)
        __asm__(NFS_LEAVE_NATIVE_CXX_UNWIND_SYMBOL);
    static int RejectCppFaultDuringUnwind(const void* exceptionPointers)
        __asm__(NFS_REJECT_CXX_UNWIND_FAULT_SYMBOL);
    // Existing platform code-address probe, normalized to a full int 0 or 1.
    static int IsValidCodePointer(void* address)
        __attribute__((noipa, force_align_arg_pointer));
    static void Terminate() __asm__(NFS_TERMINATE_CXX_PROCESS_SYMBOL);
    static void Inconsistency() __asm__(NFS_CXX_UNWIND_INCONSISTENCY_SYMBOL);
    static void* RestoreUnhandledFilter();
    static int FilterUnhandled(void* pointers);
    // The process forwarding filter is distinct from the simple thread filter.
    static int InstallUnhandledForwarder()
        __attribute__((noipa, force_align_arg_pointer));
    static int ForwardUnhandled(void* pointers)
        __attribute__((stdcall, naked, noipa));

private:
    static int ForwardUnhandledIncoming(void* const volatile* arguments)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::runtime
