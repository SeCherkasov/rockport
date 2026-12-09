#include "platform/threads.h"
#include "platform/imports.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <mutex>
#include <new>
#include "core/original.h"
#endif

namespace nfs::platform {
bool InitializeCriticalSectionWithSpin(void* section, unsigned spin) {
#ifdef _WIN32
    // Supported Windows hosts provide the non-throwing initialization API.
    return ::InitializeCriticalSectionEx(static_cast<CRITICAL_SECTION*>(section), spin, 0) != 0;
#else
    (void)spin;
    auto* mutex = new (std::nothrow) std::recursive_mutex;
    if (mutex == nullptr) {
        using SetError = void NFS_STDCALL(unsigned);
        (*reinterpret_cast<SetError**>(NFS_IMPORT_AT(SetLastError)))(8);
        return false;
    }
    // Matches Enter/Leave/DeleteCriticalSection in the Linux adapter.
    *static_cast<std::recursive_mutex**>(section) = mutex;
    return true;
#endif
}
}
