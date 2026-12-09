#include "game/net/transport/transport_stream.h"
#include "game/memory/allocation/heap.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008550C0, 36 bytes. Tears a record down: 0x00859BA0 on its first word,
// then frees the block at +0x628 and the record itself with 0x0078AF60
// (all cdecl, one word each; add esp,0xC at 0x008550DF). cdecl, `ret`.

void Destroy_8550c0(void* record) {
    TransportStream::Destroy(At<void*>(record, 0x0));
    ::nfs::memory::HeapFree(At<void*>(record, 0x628));
    ::nfs::memory::HeapFree(record);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008550c0, nfs::net::Destroy_8550c0);
NFS_DIAGNOSTIC_CODE(0x008550c0, nfs::net::Destroy_8550c0);
