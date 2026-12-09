#include "game/net/transport/peer_lookup_controller.h"
#include "game/net/transport/peer_lookup_state.h"
#include "core/hook.h"

namespace nfs::net {

int PeerLookupController::SetProperty(void* original, unsigned tag, unsigned value) {
    // Native 864850 rejects the tag before touching the record. The store keeps
    // all 32 value bits; the reporting caller owns its signed duration clamp.
    if (tag != 0x74696d65u) return -1;
    auto& lookup = *static_cast<PeerLookupRecord*>(original);
    lookup.transfer.timeout = value;
    return 0;
}

int PeerLookupController::ReadProperty(void* original, unsigned tag) {
    // A rejected query must not dereference an unread lookup argument.
    if (tag == 0x69646c65u) {
        auto& lookup = *static_cast<PeerLookupRecord*>(original);
        return lookup.state == 0 ? 1 : 0;
    }
    if (tag == 0x74696d65u) {
        auto& lookup = *static_cast<PeerLookupRecord*>(original);
        return static_cast<int>(lookup.transfer.deadlineExpired);
    }
    return -1;
}

} // namespace nfs::net

NFS_BIND_CODE(0x00864850, nfs::net::PeerLookupController::SetProperty);
NFS_DIAGNOSTIC_CODE(0x00864850, nfs::net::PeerLookupController::SetProperty);
NFS_BIND_CODE(0x00864870, nfs::net::PeerLookupController::ReadProperty);
NFS_DIAGNOSTIC_CODE(0x00864870, nfs::net::PeerLookupController::ReadProperty);
