#include "game/memory/runtime_memory.h"
#include "game/net/rooms/lobbycore.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sweep13 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x0079C410. Walks a second, circular list off the lobby singleton's
// object (head at base+0x20), comparing each node's +0x8 field against the
// fixed literal 0x0079BDE0 (some type/vtable tag) and, only when that
// matches, its +0x4 field against `self`. A hit unlinks the node
// (next/prev at +0x0/+0x4) and destroys it through the relay's far end
// 0x007C7250 (the real call site here pushes a single cdecl argument, which
// does not match the relay's declared thiscall signature -- see this file's
// header). Either way `self`'s own +0x0/+0x4 fields are cleared at the end.
void NFS_THISCALL RemoveTaggedNode_79c410(void* self) {
    void* const head = &::nfs::net::LobbyCore::Global()->links_00[4];
    void* node = At<void*>(head, 0x0u);
    while (node != head) {
        if (At<void*>(node,
            0x8u) == CodeAddress<void*>(0x0079bde0u) &&
            At<void*>(node, 0xcu) == self) {
            void* const next = At<void*>(node, 0x0u);
            void* const prev = At<void*>(node, 0x4u);
            At<void*>(prev, 0x0u) = next;
            At<void*>(next, 0x4u) = prev;
            ::nfs::memory::runtime::Release(node);
            At<void*>(self, 0x0u) = nullptr;
            At<void*>(self, 0x4u) = nullptr;
            return;
        }
        node = At<void*>(node, 0x0u);
    }
    At<void*>(self, 0x0u) = nullptr;
    At<void*>(self, 0x4u) = nullptr;
}

}  // namespace nfs::sweep13

NFS_BIND_CODE(0x0079c410, nfs::sweep13::RemoveTaggedNode_79c410);
NFS_DIAGNOSTIC_CODE(0x0079c410, nfs::sweep13::RemoveTaggedNode_79c410);
