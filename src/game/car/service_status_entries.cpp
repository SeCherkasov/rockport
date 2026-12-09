#include "game/sim/service_attachment.h"
#include "core/hook.h"
#include "platform/win32/collidewatch.h"

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) ServiceReceiver {
    unsigned char unknown00[8];
    sim::AttachedSimulationService* volatile service;
};
struct __attribute__((may_alias)) RenderServiceReceiver {
    unsigned char unknown00[0x38];
    sim::AttachedSimulationService* volatile service;
};
static_assert(offsetof(ServiceReceiver, service) == 8);
static_assert(offsetof(RenderServiceReceiver, service) == 0x38);
}  // namespace

// The two native +8 receivers adjust ECX differently before 6EE9F0, but its
// first instruction replaces ECX with the captured service stack word.
__attribute__((force_align_arg_pointer))
unsigned NFS_THISCALL ServiceReady(void* receiver) {
    auto* const view = static_cast<ServiceReceiver*>(receiver);
    return sim::AttachedSimulationService::IsReady(view->service);
}

__attribute__((force_align_arg_pointer))
unsigned NFS_THISCALL RenderServiceReady(void* receiver) {
    auto* const view = static_cast<RenderServiceReceiver*>(receiver);
    return sim::AttachedSimulationService::IsReady(view->service);
}

// Preserve the existing 6BBBB0 renderer watcher after the service query.
__attribute__((force_align_arg_pointer))
unsigned NFS_THISCALL RenderServiceReadyWatched(void* receiver) {
    const unsigned ready = RenderServiceReady(receiver);
    NoteRenderable(receiver, ready, __builtin_return_address(0));
    return ready;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a3f00, nfs::car::ServiceReady);
NFS_DIAGNOSTIC_CODE(0x006a3f00, nfs::car::ServiceReady);
NFS_BIND_CODE(0x006a4ab0, nfs::car::ServiceReady);
NFS_DIAGNOSTIC_CODE(0x006a4ab0, nfs::car::ServiceReady);
NFS_BIND_CODE(0x006b91b0, nfs::car::RenderServiceReady);
NFS_DIAGNOSTIC_CODE(0x006b91b0, nfs::car::RenderServiceReady);
NFS_BIND_CODE(0x006bbbb0, nfs::car::RenderServiceReadyWatched);
NFS_DIAGNOSTIC_CODE(0x006bbbb0, nfs::car::RenderServiceReadyWatched);
