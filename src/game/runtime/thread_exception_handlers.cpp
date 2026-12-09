#include "game/runtime/thread_exception_handlers.h"
#include "platform/imports.h"
#include "game/runtime/failure_policy.h"
#include "game/runtime/thread_record.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>


namespace nfs::runtime {
namespace {

using Handler = void();
using SetFilter = void* NFS_STDCALL(void*);

volatile ThreadRecord& CurrentThread() {
    return *ThreadRecord::Current();
}

Handler* ReadInconsistencyHandler() {
    return *reinterpret_cast<Handler* const volatile*>(
        NFS_AT(data_00906984));
}

int AcceptHandlerException(void*) {
    return 1;
}

void InvokeFreshTerminateHandler(void*) {
    CurrentThread().terminateHandler();
}

void InvokeFreshInconsistencyHandler(void*) {
    ReadInconsistencyHandler()();
}

// The existing platform slot is the same one-word stdcall adapter on both
// supported targets; no platform implementation is introduced here.
void* InstallUnhandledFilter(void* filter) {
    SetFilter* const install = *reinterpret_cast<SetFilter* const volatile*>(
        NFS_IMPORT_AT(SetUnhandledExceptionFilter));
    return install(filter);
}

}  // namespace

int ThreadExceptionHandlers::IsValidCodePointer(void* address) {
    using BadCodePointer = int NFS_STDCALL(void*);
    BadCodePointer* const probe =
        *reinterpret_cast<BadCodePointer* const volatile*>(NFS_IMPORT_AT(IsBadCodePtr));
    const int bad = probe(address);
    return bad == 0 ? 1 : 0;
}

// 0x007CFC8F: store the counter home before incrementing it.
__attribute__((noipa, force_align_arg_pointer))
unsigned ThreadExceptionHandlers::EnterNativeUnwind(
    volatile unsigned* volatile* counterHome) {
    *counterHome = &CurrentThread().pendingExceptionCount;
    const unsigned count = **counterHome + 1u;
    **counterHome = count;
    return count;
}

// 0x007CFD58: the positive branch reacquires the thread record. Return
// the address originally left in EAX, even though both callers discard it.
__attribute__((noipa, force_align_arg_pointer))
const volatile void* ThreadExceptionHandlers::LeaveNativeUnwind(
    volatile unsigned* volatile* counterHome) {
    volatile ThreadRecord& checked = CurrentThread();
    const unsigned count = checked.pendingExceptionCount;
    if (count == 0 || (count & 0x80000000u) != 0) {
        return &checked;
    }
    *counterHome = &CurrentThread().pendingExceptionCount;
    volatile unsigned* const counter = *counterHome;
    const unsigned next = *counter - 1u;
    **counterHome = next;
    return counter;
}

// A second C++ exception during unwind terminates the process; unrelated
// native exceptions continue to the next filter.
__attribute__((noipa, force_align_arg_pointer))
int ThreadExceptionHandlers::RejectCppFaultDuringUnwind(const void* exceptionPointers) {
    constexpr unsigned cppException = 0xe06d7363u;
    if (platform::RuntimeExceptionCode(exceptionPointers) == cppException) {
        CurrentThread().pendingExceptionCount = 0;
        Terminate();
    }
    return 0;
}

void ThreadExceptionHandlers::Terminate() {
    // The first query and null test are outside the armed callback scope.
    if (CurrentThread().terminateHandler != nullptr) {
        ::nfs::platform::RunWithRuntimeExceptionFilter(
            &InvokeFreshTerminateHandler, &AcceptHandlerException, nullptr);
    }
    FailurePolicy::Abort();
}

void ThreadExceptionHandlers::Inconsistency() {
    if (ReadInconsistencyHandler() != nullptr) {
        ::nfs::platform::RunWithRuntimeExceptionFilter(
            &InvokeFreshInconsistencyHandler, &AcceptHandlerException, nullptr);
    }
    Terminate();
}

void* ThreadExceptionHandlers::RestoreUnhandledFilter() {
    void* const filter = *reinterpret_cast<void* const volatile*>(
        NFS_AT(bss_009BAC18));
    return InstallUnhandledFilter(filter);
}

int ThreadExceptionHandlers::InstallUnhandledForwarder() {
    void* const previous = InstallUnhandledFilter(
        reinterpret_cast<void*>(&ForwardUnhandled));
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_009BAC18)) = previous;
    return 0;
}

}  // namespace nfs::runtime

NFS_DIAGNOSTIC_CODE(0x007cfdb0, nfs::runtime::ThreadExceptionHandlers::RejectCppFaultDuringUnwind);

NFS_BIND_CODE(0x007d0bb0, nfs::runtime::ThreadExceptionHandlers::RestoreUnhandledFilter);
NFS_DIAGNOSTIC_CODE(0x007d0bb0, nfs::runtime::ThreadExceptionHandlers::RestoreUnhandledFilter);
NFS_DIAGNOSTIC_CODE(0x007d0a20, nfs::runtime::ThreadExceptionHandlers::Terminate);
NFS_DIAGNOSTIC_CODE(0x007d0ab0, nfs::runtime::ThreadExceptionHandlers::Inconsistency);
NFS_DIAGNOSTIC_CODE(0x007d0b90, nfs::runtime::ThreadExceptionHandlers::InstallUnhandledForwarder);
NFS_DIAGNOSTIC_CODE(0x007defc0, nfs::runtime::ThreadExceptionHandlers::IsValidCodePointer);
