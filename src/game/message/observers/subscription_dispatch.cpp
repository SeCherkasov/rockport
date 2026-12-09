#include "game/message/observers/observer_list.h"

#include "core/hook.h"

namespace nfs::message {
namespace {
unsigned EventWord(const void* event, unsigned offset) {
    return *reinterpret_cast<const unsigned*>(
        static_cast<const unsigned char*>(event) + offset);
}
}  // namespace

void Subscription::Dispatch(void* event) {
    if (EventWord(event, 0) != eventId) return;
    if (EventWord(event, 0xc) != eventKind && matchAnyKind == 0) return;
    callback(event, this);
}

// 0x649E20: ECX holds the subscription, S4 the event; cdecl callback(event,self).
void NFS_THISCALL Subscription::DispatchNative(Subscription* self, void* event) {
    self->Dispatch(event);
}
}  // namespace nfs::message

NFS_BIND_CODE(0x00649e20, nfs::message::Subscription::DispatchNative);
NFS_DIAGNOSTIC_CODE(0x00649e20, nfs::message::Subscription::DispatchNative);
