#include <windows.h>

#include <bit>

#include "platform/startup.h"
#include "platform/runtime_compat.h"
#include "platform/runtime_cleanup.h"
#include "game/runtime/exception_signal_table.h"
#include "game/runtime/process_shutdown.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::platform {
namespace {
template <class T>
T& Slot(Address address) {
    return *reinterpret_cast<T*>(address);
}

struct StartupInvocation {
    int (*application)(const LaunchArguments&);
    const LaunchArguments& arguments;
    int exitCode = 0;
    bool filterEnabled = false;
    bool handlingException = false;
};

thread_local StartupInvocation* currentStartup = nullptr;

class StartupFilterScope {
public:
    explicit StartupFilterScope(StartupInvocation& startup) : previous_(currentStartup) {
        currentStartup = &startup;
    }
    ~StartupFilterScope() { currentStartup = previous_; }

    StartupFilterScope(const StartupFilterScope&) = delete;
    StartupFilterScope& operator=(const StartupFilterScope&) = delete;

private:
    StartupInvocation* previous_;
};

void InvokeApplication(void* payload) {
    auto& startup = *static_cast<StartupInvocation*>(payload);
    startup.exitCode = startup.application(startup.arguments);
}

int FilterStartupException(void* exceptionPointers, void* payload) {
    auto& startup = *static_cast<StartupInvocation*>(payload);
    if (!startup.filterEnabled) return EXCEPTION_CONTINUE_SEARCH;

    // 0x007C41E6 captures the exception code before invoking the signal table.
    const unsigned code = RuntimeExceptionCode(exceptionPointers);
    const int decision = runtime::ExceptionSignalTable::Filter(code, exceptionPointers);
    if (decision > 0) {
        startup.exitCode = std::bit_cast<int>(code);
        startup.handlingException = true;
    }
    return decision;
}

}  // namespace

// Only the process-version records still consumed by game ABI bodies.
void InitializeCompatibilityProcessState() {
    OSVERSIONINFOA version{};
    version.dwOSVersionInfoSize = sizeof(version);
    GetVersionExA(&version);
    Slot<unsigned>(NFS_AT(bss_009BAA20)) = version.dwPlatformId;
    Slot<unsigned>(NFS_AT(bss_009BAA2C)) = version.dwMajorVersion;
    Slot<unsigned>(NFS_AT(bss_009BAA30)) = version.dwMinorVersion;
    Slot<unsigned>(NFS_AT(bss_009BAA24)) = (version.dwBuildNumber & 0x7fffu) |
        (version.dwPlatformId == 2 ? 0u : 0x8000u);
    Slot<unsigned>(NFS_AT(bss_009BAA28)) =
        (version.dwMajorVersion << 8) + version.dwMinorVersion;
}

void EnableStartupExceptionFilter() {
    if (currentStartup != nullptr) currentStartup->filterEnabled = true;
}

int RunWithNativeExceptions(int (*application)(const LaunchArguments&),
                            const LaunchArguments& arguments) {
    StartupInvocation startup{application, arguments};
    {
        StartupFilterScope filter(startup);
        RunWithRuntimeExceptionFilter(InvokeApplication, FilterStartupException, &startup);
    }
    if (startup.handlingException) {
        // 0x007C4201 requests quick exit; if the host exit returns, run the
        // returning quick-cleanup path before passing the status to main.
        runtime::ProcessShutdown::Run(startup.exitCode, 1, 0);
        runtime::ProcessShutdown::Run(0, 1, 1);
    }
    return startup.exitCode;
}
}  // namespace nfs::platform
