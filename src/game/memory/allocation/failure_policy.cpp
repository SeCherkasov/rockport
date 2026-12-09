#include "game/memory/allocation/failure_policy.h"

#include "core/hook.h"

namespace nfs::memory {
namespace {
constinit volatile int gRetryMode = 0;
constinit AllocationFailurePolicy::Handler* volatile gRetryHandler = nullptr;

inline volatile int& RetryMode() {
    return gRetryMode;
}

inline AllocationFailurePolicy::Handler* volatile& RetryHandler() {
    return gRetryHandler;
}
}  // namespace

AllocationFailurePolicy::Handler* AllocationFailurePolicy::CurrentHandler() {
    return RetryHandler();
}

bool AllocationFailurePolicy::RetriesEnabled() {
    return RetryMode() != 0;
}

int AllocationFailurePolicy::RequestRetry(unsigned bytes) {
    Handler* const handler = CurrentHandler();
    if (handler == nullptr) return 0;
    return handler(bytes) != 0 ? 1 : 0;
}
}  // namespace nfs::memory

NFS_BIND_CODE(0x007d4a60, nfs::memory::AllocationFailurePolicy::CurrentHandler);
NFS_DIAGNOSTIC_CODE(0x007d4a60, nfs::memory::AllocationFailurePolicy::CurrentHandler);
