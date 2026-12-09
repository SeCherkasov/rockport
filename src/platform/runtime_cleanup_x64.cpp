#include "platform/runtime_cleanup.h"

namespace nfs::platform {

void RunWithRuntimeCleanup(void (*operation)(void*), void (*cleanup)(void*), void* payload) {
    try {
        operation(payload);
    } catch (...) {
        cleanup(payload);
        throw;
    }
    cleanup(payload);
}

}  // namespace nfs::platform
