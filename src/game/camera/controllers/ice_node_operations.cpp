#include "game/camera/controllers/ice_manager.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::camera {
namespace {
// Accepted ring-index provider: thiscall1, returns the sentinel past the end.
using RingNodeAt = ICENode* NFS_THISCALL(ICELinks*, unsigned);
ICENode* IndexedRingNode(ICELinks& links, unsigned index) {
    auto* const sentinel = reinterpret_cast<ICENode*>(&links);
    ICENode* const node = CodeAt<RingNodeAt>(0x0045d380u)(&links, index);
    return node == sentinel ? nullptr : node;
}
void DetachNode(ICENode* node, ICENode* next) {
    ICENode* const previous = node->links.previous;
    previous->links.next = next;
    next->links.previous = previous;
}
ICEManager& GlobalManager() {
    return *reinterpret_cast<ICEManager*>(NFS_AT(iceManagerStorage));
}
} // namespace

ICENode* ICERecord::NodeAt(unsigned index) {
    return IndexedRingNode(links, index);
}
ICEPoolNode* ICENodePool::NodeAt(unsigned index) {
    return reinterpret_cast<ICEPoolNode*>(IndexedRingNode(links, index));
}

void ICERecord::SweepOwnedNodes() {
    auto* const sentinel = reinterpret_cast<ICENode*>(&links);
    ICENode* node = links.next;
    while (node != sentinel) {
        // Native samples ownership before the held next link. Release can
        // change the ring, but traversal resumes from this captured successor.
        const unsigned char owned = node->owned;
        ICENode* const next = node->links.next;
        if (owned != 0) {
            DetachNode(node, next);
            memory::runtime::Release(node);
            // Read the live count only after Release; DEC wraps as a DWORD.
            linkedCount = linkedCount - 1u;
        }
        node = next;
    }
}
void ICENodePool::SweepOwnedNodes() {
    auto* const sentinel = reinterpret_cast<ICENode*>(&links);
    ICENode* node = links.next;
    while (node != sentinel) {
        const unsigned char owned = reinterpret_cast<ICEPoolNode*>(node)->owned;
        ICENode* const next = node->links.next;
        if (owned != 0) {
            DetachNode(node, next);
            memory::runtime::Release(node);
            count = __builtin_bit_cast(int, static_cast<unsigned>(count) - 1u);
        }
        node = next;
    }
}

void ICEManager::ClearTransientNodes() {
    ICENodePool* const pool = nodePool;
    pool->Clear();
    // Keep the same pool even if Clear's releases replace manager.nodePool.
    pool->SweepOwnedNodes();
}
unsigned ICEManager::HandleMessage(void* message) {
    const unsigned kind = *static_cast<const volatile unsigned*>(message);
    if (kind == 0x3b211u) {
        GlobalManager().ClearTransientNodes();
        return 1;
    }
    if (kind <= 0x8003b1ffu || kind > 0x8003b203u) return 0;
    // The accepted removal method borrows its block cell. Here that is the
    // separate outgoing copy of the held message pointer, not its contents.
    void* outgoingBlock = message;
    GlobalManager().RemoveRecordBlock(outgoingBlock);
    return 1;
}

ICENode* NFS_THISCALL GetICERecordNode(ICERecord* self, unsigned index) {
    return self->NodeAt(index);
}
ICEPoolNode* NFS_THISCALL GetICEPoolNode(ICENodePool* self, unsigned index) {
    return self->NodeAt(index);
}
void NFS_THISCALL SweepOwnedICERecordNodes(ICERecord* self) {
    self->SweepOwnedNodes();
}
void NFS_THISCALL SweepOwnedICEPoolNodes(ICENodePool* self) {
    self->SweepOwnedNodes();
}
void NFS_THISCALL ClearICETransientNodes(ICEManager* self, unsigned) {
    self->ClearTransientNodes();
}
unsigned HandleICEMessage(void* message) {
    return ICEManager::HandleMessage(message);
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00477f80, nfs::camera::GetICERecordNode);
NFS_DIAGNOSTIC_CODE(0x00477f80, nfs::camera::GetICERecordNode);
NFS_BIND_CODE(0x00477fe0, nfs::camera::GetICEPoolNode);
NFS_DIAGNOSTIC_CODE(0x00477fe0, nfs::camera::GetICEPoolNode);
NFS_BIND_CODE(0x0047aff0, nfs::camera::SweepOwnedICERecordNodes);
NFS_DIAGNOSTIC_CODE(0x0047aff0, nfs::camera::SweepOwnedICERecordNodes);
NFS_BIND_CODE(0x0047b250, nfs::camera::SweepOwnedICEPoolNodes);
NFS_DIAGNOSTIC_CODE(0x0047b250, nfs::camera::SweepOwnedICEPoolNodes);
NFS_BIND_CODE(0x0047fb20, nfs::camera::ClearICETransientNodes);
NFS_DIAGNOSTIC_CODE(0x0047fb20, nfs::camera::ClearICETransientNodes);
NFS_BIND_CODE(0x0047fb40, nfs::camera::HandleICEMessage);
NFS_DIAGNOSTIC_CODE(0x0047fb40, nfs::camera::HandleICEMessage);
