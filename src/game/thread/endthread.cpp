#include "game/runtime/thread_record.h"
#include "game/runtime/failure_policy.h"
#include "platform/threads.h"
#include "platform/thread_runtime.h"
#include <cstdarg>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/thread/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// EndThread, EA library unit 28.

namespace nfs::thread {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0085D7F0, 69 bytes. Thread exit (_endthreadex shape): the hook at
// 0x00906244 runs when set, the per-thread data is fetched
// -- a null one is fatal error 0x10 (0x007C4240) -- and freed
// through its C++ owner, then ExitThread with the code.
// cdecl, does not return.
using Hook85d7f0Fn = void();

void EndThread_85d7f0(unsigned code) {
    if (Global<Hook85d7f0Fn*>(NFS_AT(data_00906244)) != nullptr) {
        Global<Hook85d7f0Fn*>(NFS_AT(data_00906244))();
    }
    runtime::ThreadRecord* const data = runtime::ThreadRecord::Current();
    if (data == nullptr) {
        runtime::FailurePolicy::ReportAndExit(0x10);
    }
    ::nfs::platform::ReleaseThreadRuntimeRecord(data);
    ::nfs::platform::ExitThread(code);
}

}  // namespace nfs::thread

NFS_BIND_CODE(0x0085d7f0, nfs::thread::EndThread_85d7f0);
NFS_DIAGNOSTIC_CODE(0x0085d7f0, nfs::thread::EndThread_85d7f0);
