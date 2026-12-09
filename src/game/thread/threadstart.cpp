#include "game/thread/thread_entry.h"

#include "game/runtime/exception_signal_table.h"
#include "game/runtime/process_shutdown.h"
#include "game/runtime/thread_record.h"
#include "platform/runtime_cleanup.h"
#include "platform/thread_runtime.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/thread/original_data/objects.h"

#include <bit>

namespace nfs::thread {
// The default for both replaceable thread lifecycle hooks.
void NoThreadLifecycleHook() {}

namespace {
using Entry = unsigned NFS_PLATFORM_CALL(void*);
using StartupHook = void();

struct ThreadInvocation {
    runtime::ThreadRecord& record;
    unsigned exceptionCode = 0;
    bool handlingException = false;
};

void InvokeThread(void* payload) {
    auto& run = *static_cast<ThreadInvocation*>(payload);
    static_assert(offsetof(runtime::ThreadRecord, unk_4c) == 0x4c);
    static_assert(offsetof(runtime::ThreadRecord, unk_50) == 0x50);
    const volatile runtime::ThreadRecord& record = run.record;
    auto* const argument = reinterpret_cast<void*>(record.unk_50);
    auto* const entry = reinterpret_cast<Entry*>(record.unk_4c);
    EndThread_85d7f0(entry(argument));
}

int FilterThreadException(void* exceptionPointers, void* payload) {
    auto& run = *static_cast<ThreadInvocation*>(payload);
    const unsigned code = platform::RuntimeExceptionCode(exceptionPointers);
    const int decision = runtime::ExceptionSignalTable::Filter(code, exceptionPointers);
    if (decision > 0) {
        run.exceptionCode = code;
        run.handlingException = true;
    }
    return decision;
}
}

// 0x0085D6E0 adopts the game record and runs its startup hook before
// enabling the filter for the thread body and normal thread exit.
__attribute__((force_align_arg_pointer)) unsigned NFS_PLATFORM_CALL RunStartedThread(void* record) {
    auto* const adopted = static_cast<runtime::ThreadRecord*>(platform::AdoptThreadRuntimeRecord(record));
    auto& hook = *reinterpret_cast<StartupHook* volatile*>(NFS_AT(data_00906240));
    if (hook != nullptr) hook();

    ThreadInvocation run{*adopted};
    platform::RunWithRuntimeExceptionFilter(InvokeThread, FilterThreadException, &run);
    if (run.handlingException) {
        // 0x0085D7C3 uses the exception status as the quick process exit code.
        runtime::ProcessShutdown::Run(std::bit_cast<int>(run.exceptionCode), 1, 0);
    }
    return 0;
}
}

NFS_BIND_CODE(0x007c4390, nfs::thread::NoThreadLifecycleHook);
NFS_DIAGNOSTIC_CODE(0x007c4390, nfs::thread::NoThreadLifecycleHook);
