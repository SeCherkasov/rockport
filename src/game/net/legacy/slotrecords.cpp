#include "game/net/transport/session_packet_dispatcher.h"
#include "game/net/sessions/session_peer_table.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The three 0x1C-byte records at 0x009B4250 (up to 0x009B42A4): +0x0 the
// slot index, +0x4 the id (-1 when free). SetPeerMode and
// ApplyPeerState walk the same records.

namespace nfs::net {

// 0x007A1380, 55 bytes. No caller in the image. The first record, in
// order, whose id is not -1 and whose index is `index` has its id switched
// on (0x007A11D0 with 1). The walk is a do-while with a signed bound
// (`jl`); the found record is never null, and its `test eax,eax` guard
// cannot fail. Cdecl, bare `ret`; with no match the original leaves the
// bound in eax, which no one reads.
void EnableByIndex_7a1380(int index) {
    const unsigned char* entry =
        ::nfs::OpaqueAt<const unsigned char>(::nfs::net::SessionPeerTableAddress());
    const int end = reinterpret_cast<int>(
        ::nfs::Opaque(entry + ::nfs::net::kSessionPeerTableSize));
    do {
        const int id = *reinterpret_cast<const int*>(entry + 0x4);
        if (id != -1 && *reinterpret_cast<const int*>(entry) == index) {
            SessionPacketDispatcher::SetPeerMode(id, 1u);
            return;
        }
        entry += 0x1c;
    } while (reinterpret_cast<int>(entry) < end);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a1380, nfs::net::EnableByIndex_7a1380);
NFS_DIAGNOSTIC_CODE(0x007a1380, nfs::net::EnableByIndex_7a1380);
