#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sim {
void NFS_THISCALL CDispatcher_RemoveListener(void* self, unsigned first, unsigned second);
}  // namespace nfs::sim



namespace nfs::car {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Sim::Internal::CDispatcher::RemoveListener, reached through the address:
// the original calls it there, and the call has to land on whatever stands
// at 0x006F7FE0.
using RemoveListenerFn = void NFS_THISCALL(void* self, unsigned first,
                                           unsigned second);

void* Dispatcher() {
    return NFS_OBJ(bss_00988ECC);
}

}  // namespace

void RemoveListener_6f8180(unsigned first) {
    ::nfs::Named<RemoveListenerFn>(&::nfs::sim::CDispatcher_RemoveListener)(Dispatcher(), first, 0u);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006f8180, nfs::car::RemoveListener_6f8180);
NFS_DIAGNOSTIC_CODE(0x006f8180, nfs::car::RemoveListener_6f8180);
