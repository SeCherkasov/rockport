#include "game/memory/allocation/heap.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// A record holding a socket at +0x0, a buffer at +0x130 and a 60-second
// timeout at +0x148 (the setup 0x00863BA0 stores 0xEA60 there): its
// teardown. Neither the setup nor the teardown is referenced anywhere in
// the image -- no call, no jump, no stored address.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0084AF90 -- shutdown of a socket, cdecl, two words; 0x0084AF40 -- the
// socket freed, cdecl, one word (net/socketattach.cpp,
// msvc/writewidestring.cpp); 0x0078AF60 -- the block freed, cdecl, one word.

// The record in esi (`mov eax,[esi]` at 0x00863BE0, esi never written).
void Close_863be0Body(void* record) {
    if (At<void*>(record, 0x0) != nullptr) {
        SocketRecordPrefix::ShutdownDirections(reinterpret_cast<SocketRecordPrefix*>(At<void*>(record, 0x0)),
                                                       2);
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(At<void*>(record, 0x0)));
    }
    void* const buffer = At<void*>(record, 0x130);
    At<void*>(record, 0x0) = nullptr;
    ::nfs::memory::HeapFree(buffer);
}

}  // namespace

// 0x00863BE0, 45 bytes. A socket at +0x0 is shut down both ways (how 2) and
// freed; +0x0 is cleared in either case and the buffer at +0x130 freed.
// Nothing on the stack, bare `ret`.
NFS_TAKE_ESI_CDECL_R(0, void, Close_863be0, (), Close_863be0Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x00863be0, nfs::net::Close_863be0);
NFS_DIAGNOSTIC_CODE(0x00863be0, nfs::net::Close_863be0);
