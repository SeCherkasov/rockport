#include "game/memory/pools/fast_memory.h"
#include "game/containers/linked_list.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::containers {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
unsigned BucketAddress() { return NFS_AT(fastMemoryPool, 4); }

struct ResetRing {
    unsigned first;
    bool empty;
};
ResetRing ResetFast16Ring(unsigned owner) {
    const unsigned head = Cell(owner + 4u);
    const unsigned first = Cell(head);
    Cell(head) = head;
    // The first write can alias the owner's head cell. Native reads it again.
    const unsigned resetHead = Cell(owner + 4u);
    Cell(resetHead + 4u) = resetHead;
    const unsigned stop = Cell(owner + 4u);
    // The comparison's operands are captured before size=0, including aliases.
    const bool empty = first == stop;
    Cell(owner + 8u) = 0u;
    return {first, empty};
}
}  // namespace

// Native 5D32A0/5D4130: retain the sentinel and return the final held node.
__attribute__((noipa, force_align_arg_pointer))
RingLinks* NodeList::ClearFast16Nodes() {
    const unsigned owner = Address(this);
    const ResetRing reset = ResetFast16Ring(owner);
    unsigned node = reset.first;
    if (!reset.empty) {
        // Unlike destruction, an empty clear does not read the fast bucket.
        unsigned bucket = Cell(BucketAddress());
        do {
            const unsigned next = Cell(node);
            Cell(node) = bucket;
            bucket = node;
            Cell(BucketAddress()) = bucket;
            const unsigned stop = Cell(owner + 4u);
            node = next;
            if (next == stop) break;
        } while (true);
    }
    return reinterpret_cast<RingLinks*>(node);
}

// Native 5D33A0: recycle the sentinel after all nodes, then clear the owner head.
__attribute__((noipa, force_align_arg_pointer))
RingLinks* NodeList::DestroyFast16Storage() {
    const unsigned owner = Address(this);
    const ResetRing reset = ResetFast16Ring(owner);
    unsigned bucket = Cell(BucketAddress());
    if (!reset.empty) {
        unsigned node = reset.first;
        do {
            const unsigned next = Cell(node);
            Cell(node) = bucket;
            bucket = node;
            Cell(BucketAddress()) = bucket;
            const unsigned stop = Cell(owner + 4u);
            node = next;
            if (next == stop) break;
        } while (true);
    }
    const unsigned head = Cell(owner + 4u);
    if (head != 0u) {
        Cell(head) = bucket;
        Cell(BucketAddress()) = head;
    }
    Cell(owner + 4u) = 0u;
    return reinterpret_cast<RingLinks*>(head);
}

__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL ClearFast16ListFront(NodeList* list) {
    return list->ClearFast16Nodes();
}
__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL ClearEmbeddedFast16ListFront(void* self) {
    return reinterpret_cast<NodeList*>(Address(self) + 0x64u)->ClearFast16Nodes();
}
__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL DestroyFast16ListFront(NodeList* list) {
    return list->DestroyFast16Storage();
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x005d32a0, nfs::containers::ClearFast16ListFront);
NFS_DIAGNOSTIC_CODE(0x005d32a0, nfs::containers::ClearFast16ListFront);
NFS_BIND_CODE(0x005d4130, nfs::containers::ClearEmbeddedFast16ListFront);
NFS_DIAGNOSTIC_CODE(0x005d4130, nfs::containers::ClearEmbeddedFast16ListFront);
NFS_BIND_CODE(0x005d33a0, nfs::containers::DestroyFast16ListFront);
NFS_DIAGNOSTIC_CODE(0x005d33a0, nfs::containers::DestroyFast16ListFront);
