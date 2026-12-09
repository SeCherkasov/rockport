#include "game/camera/controllers/ice_manager.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"

namespace nfs::str { int Compare(const char*, const char*); }

namespace nfs::camera {
namespace {
void UnlinkNode(ICENode& node) {
    ICENode* const next = node.links.next;
    ICENode* const previous = node.links.previous;
    previous->links.next = next;
    next->links.previous = previous;
}

// Pool-list nodes have a shorter observed prefix than record-list nodes.
// Only their links and ownership byte are used by 47CBA0.
struct __attribute__((may_alias)) PoolNodePrefix {
    ICELinks links;
    unsigned char unk08[6];
    volatile unsigned char owned;
};
static_assert(offsetof(PoolNodePrefix, owned) == 0x0e);
}

ICERecord* ICERecord::Initialize() {
    auto* const head = reinterpret_cast<ICENode*>(&links);
    key = 0;
    kind = 4;
    linkedCount = 0;
    links.next = head;
    links.previous = head;
    return this;
}

void ICERecord::ClearNodes() {
    auto* const head = reinterpret_cast<ICENode*>(&links);
    linkedCount = 0;
    while (links.next != head) {
        ICENode* const node = links.next;
        UnlinkNode(*node);
        // Ownership is read after both link publications. Borrowed nodes are
        // detached too, and the current head is read again after Release.
        if (node->owned != 0) memory::runtime::Release(node);
    }
}

ICENode* ICERecord::FindNamedNode(const char* name) {
    auto* const head = reinterpret_cast<ICENode*>(&links);
    ICENode* node = links.next;
    while (node != head) {
        const char* const nodeName = reinterpret_cast<const char*>(
            reinterpret_cast<unsigned>(node) + 0x17u);
        if (str::Compare(name, nodeName) == 0) return node;
        // Compare may call out. Keep the selected node held, then read its
        // next link after the call, rather than caching a future node.
        node = node->links.next;
    }
    return nullptr;
}

void ICENodePool::Clear() {
    auto* const head = reinterpret_cast<ICENode*>(&links);
    count = 0;
    while (links.next != head) {
        ICENode* const node = links.next;
        UnlinkNode(*node);
        if (reinterpret_cast<PoolNodePrefix*>(node)->owned != 0)
            memory::runtime::Release(node);
    }
}

ICERecord* NFS_THISCALL InitializeICERecord(ICERecord* self) {
    return self->Initialize();
}
void NFS_THISCALL ClearICERecordNodes(ICERecord* self) {
    self->ClearNodes();
}
ICENode* NFS_THISCALL FindNamedICERecordNode(ICERecord* self, const char* name) {
    return self->FindNamedNode(name);
}
void NFS_THISCALL ClearICENodePool(ICENodePool* self) {
    self->Clear();
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0047CAC0, nfs::camera::InitializeICERecord);
NFS_DIAGNOSTIC_CODE(0x0047CAC0, nfs::camera::InitializeICERecord);
NFS_BIND_CODE(0x0047CB10, nfs::camera::ClearICERecordNodes);
NFS_DIAGNOSTIC_CODE(0x0047CB10, nfs::camera::ClearICERecordNodes);
NFS_BIND_CODE(0x00477FA0, nfs::camera::FindNamedICERecordNode);
NFS_DIAGNOSTIC_CODE(0x00477FA0, nfs::camera::FindNamedICERecordNode);
NFS_BIND_CODE(0x0047CBA0, nfs::camera::ClearICENodePool);
NFS_DIAGNOSTIC_CODE(0x0047CBA0, nfs::camera::ClearICENodePool);
