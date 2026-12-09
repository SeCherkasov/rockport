#include "game/net/transport/peer_handler_slots.h"

#include "core/hook.h"

namespace nfs::net {
namespace {

template <class T>
volatile T& LinkField(void* link, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(link) + offset);
}

template <unsigned Callback, unsigned Context>
int SetIfAvailable(void* link, const void* callback, void* context) {
    auto& slot = LinkField<const void*>(link, Callback);
    if (slot != nullptr && callback != nullptr) {
        return -5;
    }
    slot = callback;
    LinkField<void*>(link, Context) = context;
    return 0;
}

}  // namespace

int PeerHandlerSlots::SetMessage(void* link, const void* callback, void* context) {
    return SetIfAvailable<0x24, 0x20>(link, callback, context);
}

int PeerHandlerSlots::SetJoin(void* link, const void* callback, void* context) {
    if (link == nullptr) {
        return -3;
    }
    LinkField<const void*>(link, 0x34) = callback;
    LinkField<void*>(link, 0x30) = context;
    return 0;
}

int PeerHandlerSlots::SetLeave(void* link, const void* callback, void* context) {
    return SetIfAvailable<0x58, 0x5c>(link, callback, context);
}

int PeerHandlerSlots::SetClose(void* link, const void* callback, void* context) {
    return SetIfAvailable<0x1c, 0x18>(link, callback, context);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00837100, nfs::net::PeerHandlerSlots::SetMessage);
NFS_DIAGNOSTIC_CODE(0x00837100, nfs::net::PeerHandlerSlots::SetMessage);
NFS_BIND_CODE(0x00836fd0, nfs::net::PeerHandlerSlots::SetJoin);
NFS_DIAGNOSTIC_CODE(0x00836fd0, nfs::net::PeerHandlerSlots::SetJoin);
NFS_BIND_CODE(0x00837130, nfs::net::PeerHandlerSlots::SetLeave);
NFS_DIAGNOSTIC_CODE(0x00837130, nfs::net::PeerHandlerSlots::SetLeave);
NFS_BIND_CODE(0x008370d0, nfs::net::PeerHandlerSlots::SetClose);
NFS_DIAGNOSTIC_CODE(0x008370d0, nfs::net::PeerHandlerSlots::SetClose);
