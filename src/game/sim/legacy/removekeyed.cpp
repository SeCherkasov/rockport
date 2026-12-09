#include <cstring>
#include "core/hook.h"
#include "core/original.h"

// RemoveKeyed, zSim.obj.

namespace nfs::sim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// A node of the ring hangs by its link at +0x18; the owner's head is at
// +0x58, so the head itself stands for a node at owner + 0x40. The sums are
// kept integers, as `lea; test` asks of each, so they are not folded.
unsigned NodeOf(unsigned link) {
    return link != 0u ? link - 0x18u : 0u;
}

}  // namespace

// 0x006EECE0, 86 bytes. A slot of five tables. thiscall, `ret 0x4`. The
// node of the ring at +0x58 whose +0x58 is `key` is unlinked and deleted
// through slot +0x00 with 1, by a tail jump that hands the slot our own
// stack word; with none, eax is the end of the walk.
void* NFS_THISCALL RemoveKeyed_6eece0(void* self, unsigned key) {
    const unsigned head = reinterpret_cast<unsigned>(self) + 0x58u;
    const unsigned end = NodeOf(head);
    unsigned node = NodeOf(At<unsigned>(self, 0x58));
    while (node != end) {
        void* const current = reinterpret_cast<void*>(node);
        if (At<unsigned>(current, 0x58) == key) {
            void* const next = At<void*>(current, 0x18);
            void* const previous = At<void*>(current, 0x1c);
            At<void*>(previous, 0x0) = next;
            At<void*>(next, 0x4) = previous;
            using DeleteFn = void* NFS_THISCALL(void* self, unsigned flags);
            return Slot<DeleteFn>(current, 0x0)(current, 1u);
        }
        node = NodeOf(At<unsigned>(current, 0x18));
    }
    return reinterpret_cast<void*>(end);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006eece0, nfs::sim::RemoveKeyed_6eece0);
NFS_DIAGNOSTIC_CODE(0x006eece0, nfs::sim::RemoveKeyed_6eece0);
