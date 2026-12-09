#include "platform/startup.h"
#include "platform/runtime_compat.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::platform {
namespace {
template <class T>
T& Slot(Address address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Fixed process-version records for the retained Windows game ABI.
void InitializeCompatibilityProcessState() {
    Slot<unsigned>(NFS_AT(bss_009BAA20)) = 2;
    Slot<unsigned>(NFS_AT(bss_009BAA2C)) = 5;
    Slot<unsigned>(NFS_AT(bss_009BAA30)) = 1;
    Slot<unsigned>(NFS_AT(bss_009BAA24)) = 2600;
    Slot<unsigned>(NFS_AT(bss_009BAA28)) = 0x501;
}

void EnableStartupExceptionFilter() {}

int RunWithNativeExceptions(int (*application)(const LaunchArguments&),
                            const LaunchArguments& arguments) {
    return application(arguments);
}
} // namespace nfs::platform
