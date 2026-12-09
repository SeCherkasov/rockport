#include "core/hook.h"
#include "game/memory/allocation/network_heap.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The receive buffer of a fetch: the fetch arrives in esi and the capacity in
// eax, which no calling convention says, so the entry is a TAKE thunk.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00863BA0, 61 bytes. Clears the words at +0x00 and +0x114, records the
// capacity at +0x134 and allocates that many bytes through the counted pool
// (0x0078AF30) into +0x130. Without a block the answer is -1; with one the
// timeout at +0x148 becomes 60000 and the answer is 1. Fetch in esi, capacity
// in eax, no stack words, cdecl, bare `ret`.

int OpenBuffer_863ba0Body(void* self, unsigned size) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x114) = 0;
    At<unsigned>(self, 0x134) = size;
    void* const block = ::nfs::memory::AllocateNetworkBlock(size);
    At<void*>(self, 0x130) = block;
    if (block == nullptr) {
        return -1;
    }
    At<unsigned>(self, 0x148) = 0xea60;
    return 1;
}

}  // namespace

NFS_TAKE_ESI_EAX_CDECL_R(0, int, OpenBuffer_863ba0, (), OpenBuffer_863ba0Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x00863ba0, nfs::net::OpenBuffer_863ba0);
NFS_DIAGNOSTIC_CODE(0x00863ba0, nfs::net::OpenBuffer_863ba0);
