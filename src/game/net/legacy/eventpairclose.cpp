#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// A pair of socket words: +0x00 the one in use, +0x04 the one it was taken
// from. Nothing in the image calls 0x00863FF0 or holds its address; the
// body is taken for its own shape.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0084AF90 Shutdown -- cdecl, (socket, how). Ours (net/socket.cpp).
// 0x0084AF40 CloseSocket -- cdecl, one word. Ours (net/socketops.cpp).
// 0x0084AF70 -- cdecl, one word. Ours (net/eventclose.cpp).

// 0x00863FF0, 68 bytes. With +0x00 empty, nothing. When it differs from
// +0x04, it is shut down both ways (0x0084AF90 with 2), +0x00 is read again
// and closed (0x0084AF40), and only +0x00 is cleared. When the two are the
// same, the stack word decides: zero leaves both, anything else closes the
// word through 0x0084AF70 and clears +0x04, then +0x00. No caller exists to
// read the answer, which is left void.
void ClosePair_863ff0Body(void* pair, int closeShared) {
    void* const socket = At<void*>(pair, 0x0);
    if (socket == nullptr) {
        return;
    }
    if (socket != At<void*>(pair, 0x4)) {
        SocketRecordPrefix::ShutdownDirections(reinterpret_cast<SocketRecordPrefix*>(socket), 2);
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(At<void*>(pair, 0x0)));
        At<void*>(pair, 0x0) = nullptr;
        return;
    }
    if (closeShared == 0) {
        return;
    }
    SocketRecordPrefix::RetireIfOwned(reinterpret_cast<SocketRecordPrefix*>(socket));
    At<void*>(pair, 0x4) = nullptr;
    At<void*>(pair, 0x0) = nullptr;
}

// The pair in esi, one stack word; cdecl, bare `ret`.
NFS_TAKE_ESI_CDECL_R(1, void, ClosePair_863ff0,
                     ([[maybe_unused]] int closeShared), ClosePair_863ff0Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x00863ff0, nfs::net::ClosePair_863ff0);
NFS_DIAGNOSTIC_CODE(0x00863ff0, nfs::net::ClosePair_863ff0);
