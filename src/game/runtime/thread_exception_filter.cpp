#include "core/hook.h"
#include "game/runtime/thread_exception_handlers.h"

namespace nfs::runtime {
// 0x007C9070. Decline the exception, terminating only for the C++ exception code.
int ThreadExceptionHandlers::FilterUnhandled(void* pointers) {
    void* const record = *static_cast<void**>(pointers);
    const unsigned code = *static_cast<unsigned*>(record);
    if (code == 0xe06d7363u) {
        ::nfs::runtime::ThreadExceptionHandlers::Terminate();
    }
    return 0;
}
}  // namespace nfs::runtime

NFS_DIAGNOSTIC_CODE(0x007c9070, nfs::runtime::ThreadExceptionHandlers::FilterUnhandled);
