#include "platform/startup.h"
#include "platform/runtime_compat.h"
#include "platform/thread_runtime.h"
#include "game/memory/runtime_memory.h"
#include "game/file/descriptors/registry.h"
#include "game/runtime/process_shutdown.h"
#include "game/runtime/environment.h"
#include "game/runtime/lifecycle_callbacks.h"
#include "game/runtime/locale/multibyte_tables.h"
#include "core/log.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

#include "platform/runtime_environment.h"

// These implementations belong to the game's allocation/file/EH contracts,
// not the compiler startup. Keep the boundary explicit and shared by both OSes.

namespace nfs::platform {
namespace {
template <class T>
T& Slot(Address address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

bool InitializeRuntime(const LaunchArguments& arguments) {
    InitializeCompatibilityProcessState();
    if (!memory::runtime::InitializeHeap(true) || !InitializeThreadRuntime()) {
        LogError("Game allocation/thread state initialization failed");
        return false;
    }
    EnableStartupExceptionFilter();
    if (file::DescriptorRegistry::Initialize() < 0) {
        LogError("Game file table initialization failed");
        return false;
    }
    // 0x007DDC00 initializes the character tables used by getenv/locale and
    // command parsing. It was formerly hidden inside the retail argv builder.
    runtime::MultibyteTables::InitializeDefault();
    Slot<int>(NFS_AT(bss_009BAA34)) = arguments.count;
    Slot<char**>(NFS_AT(bss_009BAA38)) = arguments.values;
    Slot<char*>(NFS_AT(bss_009BAA50)) =
        arguments.count > 0 ? arguments.values[0] : nullptr;
    char** environment = detail::CopyEnvironment(arguments.environment,
        [](unsigned bytes) {
            return memory::runtime::Allocate(bytes, false);
        },
        [](void* block) { memory::runtime::Release(block); });
    if (environment == nullptr) {
        LogError("Game environment initialization failed");
        return false;
    }
    runtime::Environment::InstallNarrowBlock(environment);
    if (runtime::RuntimeInitializers::Run(1) != 0) {
        LogError("Game static initialization failed");
        return false;
    }
    runtime::Environment::CaptureInitialBlock();
    return true;
}

void ShutdownRuntime() {
    // Preserve game quick-exit cleanup. Host atexit and GCC runtime teardown
    // run normally after main returns; game callbacks retain their old policy.
    runtime::ProcessShutdown::Run(0, 1, 1);
    // Release native locale/EH state while its allocator and locks are live.
    ReleaseThreadRuntimeRecord();
}

ProcessSession::ProcessSession() : ready_(PrepareProcess()) {}

ProcessSession::~ProcessSession() {
    FinishProcess();
}

RuntimeSession::RuntimeSession(const LaunchArguments& arguments)
    : ready_(InitializeRuntime(arguments)) {}

RuntimeSession::~RuntimeSession() {
    // Partial startup retains the existing failure policy: game cleanup is
    // valid only once all runtime initializers have completed.
    if (ready_) ShutdownRuntime();
}
}  // namespace nfs::platform
