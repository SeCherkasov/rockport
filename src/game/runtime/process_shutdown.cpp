#include "game/runtime/process_shutdown.h"
#include "platform/imports.h"
#include "game/file/streams/registry.h"
#include "game/runtime/exit_registry.h"
#include "game/runtime/lifecycle_callbacks.h"
#include "game/runtime/thread_exception_handlers.h"
#include "platform/threads.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {
namespace {
template<class T> T& Slot(unsigned address) { return *OpaqueAt<T>(address); }
using TerminateProcess = int NFS_STDCALL(void*, unsigned);
using ResolveFunction = void* NFS_STDCALL(void*, const char*);
using ExitProcess = void NFS_STDCALL(unsigned);
struct ShutdownOperation { int code; int quick; int returnToCaller; };

struct ShutdownState {
    signed char returnToCaller;
    int cleanupStarted;
    int exitPending;
};
static_assert(offsetof(ShutdownState, cleanupStarted) == 4);
static_assert(offsetof(ShutdownState, exitPending) == 8);
static_assert(sizeof(ShutdownState) == 12);

constinit ShutdownState shutdownState{};

volatile ShutdownState& State() {
    return shutdownState;
}

void RunShutdownCallbacks(void* payload) {
    const auto& operation = *static_cast<ShutdownOperation*>(payload);
    if (State().exitPending == 1)
        Slot<TerminateProcess*>(NFS_IMPORT_AT(TerminateProcess))(
            platform::CurrentProcess(), static_cast<unsigned>(operation.code));
    State().cleanupStarted = 1;
    State().returnToCaller = static_cast<signed char>(operation.returnToCaller);
    if (operation.quick == 0) {
        ExitRegistry::Drain();
        file::StreamRegistry::Shutdown();
    }
    ThreadExceptionHandlers::RestoreUnhandledFilter();
}

void FinishShutdownCallbacks(void* payload) {
    const auto& operation = *static_cast<ShutdownOperation*>(payload);
    if (operation.returnToCaller != 0) ExitRegistry::Unlock();
}
}

bool ProcessShutdown::IsReturningToCaller() { return State().returnToCaller != 0; }

void ProcessShutdown::Exit(int code) { Run(code, 0, 0); }
void ProcessShutdown::ExitWithoutRegisteredCallbacks(int code) { Run(code, 1, 0); }

void ProcessShutdown::ExitHost(unsigned code) {
    // Keep the host-exit interception installed by the platform. Its logging
    // and renderer checkpoint must run before the native process disappears.
    void* const module = platform::ModuleHandle(reinterpret_cast<const char*>(NFS_AT(rdata_008B8C4C)));
    if (module != nullptr) {
        auto* const exit = reinterpret_cast<ExitProcess*>(
            Slot<ResolveFunction*>(NFS_IMPORT_AT(GetProcAddress))(
                module, reinterpret_cast<const char*>(NFS_AT(rdata_008B8C3C))));
        if (exit != nullptr) exit(code);
    }
    Slot<ExitProcess*>(NFS_IMPORT_AT(ExitProcess))(code);
}
// The physical security-report frame forwards the machine return from Run.
__attribute__((noipa))
void ProcessShutdown::Run(int code, int quick, int returnToCaller) {
    ExitRegistry::Lock();
    ShutdownOperation operation{code, quick, returnToCaller};
    // Original 0x7ca3a0 arms its finally after Lock and disarms before ExitHost.
    platform::RunWithRuntimeCleanup(RunShutdownCallbacks, FinishShutdownCallbacks, &operation);
    if (returnToCaller != 0) return;
    State().exitPending = 1;
    ExitHost(static_cast<unsigned>(code));
}
}

NFS_BIND_CODE(0x007ca320, nfs::runtime::ProcessShutdown::Exit);
NFS_DIAGNOSTIC_CODE(0x007ca320, nfs::runtime::ProcessShutdown::Exit);
NFS_BIND_CODE(0x007ca340, nfs::runtime::ProcessShutdown::ExitWithoutRegisteredCallbacks);
NFS_DIAGNOSTIC_CODE(0x007ca340, nfs::runtime::ProcessShutdown::ExitWithoutRegisteredCallbacks);
NFS_BIND_CODE(0x007ca3a0, nfs::runtime::ProcessShutdown::Run);
NFS_DIAGNOSTIC_CODE(0x007ca3a0, nfs::runtime::ProcessShutdown::Run);
NFS_BIND_CODE(0x007ca4d0, nfs::runtime::ProcessShutdown::ExitHost);
NFS_DIAGNOSTIC_CODE(0x007ca4d0, nfs::runtime::ProcessShutdown::ExitHost);
