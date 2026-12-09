#include "game/net/sessions/online_manager_storage.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void BroadcastExcept_79feb0(int except, int kind, void* packet, int flag);
}  // namespace nfs::net



namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape21

namespace nfs::net {

void SessionPacketDispatcher::ForwardNotice(BitStreamRecord* reader, unsigned source) {
    BroadcastExcept_79feb0(static_cast<int>(source), 5, reader, 0);
}

void SessionPacketDispatcher::ForwardPlayerState(BitStreamRecord* reader, unsigned source) {
    reinterpret_cast<OnlineManager*>(NFS_AT_INT(onlineManagerStorage))->ReceivePlayerState(reader);
    BroadcastExcept_79feb0(static_cast<int>(source), 13, reader, 1);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a0650, nfs::net::SessionPacketDispatcher::ForwardNotice);
NFS_DIAGNOSTIC_CODE(0x007a0650, nfs::net::SessionPacketDispatcher::ForwardNotice);
NFS_BIND_CODE(0x007a0680, nfs::net::SessionPacketDispatcher::ForwardPlayerState);
NFS_DIAGNOSTIC_CODE(0x007a0680, nfs::net::SessionPacketDispatcher::ForwardPlayerState);

namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape24

namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape25

namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape27
