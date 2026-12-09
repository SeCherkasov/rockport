#include "game/world/spatial/spacenode.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/memory/pools/objpool.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"


namespace nfs::world {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
containers::RingLinks* DeferredSpaceNodesRing() {
    return reinterpret_cast<containers::RingLinks*>(NFS_AT(bss_009B0BC8));
}
void ReleaseDeferredSpaceNodes() { DeferredSpaceNodesRing()->ClearDeleting(0x10u); }
int InitializeDeferredSpaceNodes() {
    containers::RingLinks::InitializeSentinel(DeferredSpaceNodesRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseDeferredSpaceNodes);
}

using Member75d100Fn = void NFS_THISCALL(void*);
}  // namespace

// 0x007592e0; original normal-only EH qualification is unchanged.
SpaceNode* NFS_THISCALL SpaceNode::Initialize(SpaceNode* entry, void* parent) {
    void* const self = entry;
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<unsigned>(at, 0x0) = NFS_AT(rdata_008B5090, 0x1c);
    At<void*>(at, 0x18) = at + 0x18;
    At<void*>(at, 0x1c) = at + 0x18;
    At<unsigned>(at, 0xe8) = 0;
    At<unsigned>(at, 0xf4) = 1;
    for (unsigned row = 0; row != 4; ++row) {
        for (unsigned column = 0; column != 4; ++column) {
            At<unsigned>(at, 0x60 + row * 0x10 + column * 4) =
                row == column ? 0x3f800000u : 0u;
        }
    }
    At<unsigned>(at, 0xb0) = 0;
    At<unsigned>(at, 0xb4) = 0;
    At<unsigned>(at, 0xb8) = 0;
    At<unsigned>(at, 0xd0) = 0;
    At<unsigned>(at, 0xd4) = 0;
    At<unsigned>(at, 0xd8) = 0;
    At<unsigned>(at, 0xc0) = 0;
    At<unsigned>(at, 0xc4) = 0;
    At<unsigned>(at, 0xc8) = 0;
    At<unsigned>(at, 0xf0) = 0;
    SpaceNode::SetParent(static_cast<SpaceNode*>(self), parent);
    At<unsigned>(at, 0xf8) = 0;
    return static_cast<SpaceNode*>(self);
}

// 0x007567f0; original normal-only EH qualification is unchanged.
void NFS_THISCALL SpaceNode::Destroy(SpaceNode* entry) {
    void* const self = entry;
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<unsigned>(at, 0x0) = NFS_AT(rdata_008B5090, 0x1c);
    SpaceNode::DrainChildren(static_cast<SpaceNode*>(self));
    unsigned char* const model = At<unsigned char*>(at, 0xf0);
    if (model != nullptr) {
        void* const next = At<void*>(at, 0x10);
        void* const prev = At<void*>(at, 0x14);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        At<void*>(at, 0xf0) = nullptr;
        if (--At<int>(model, 0xe8) == 0) {
            SpaceNode::DetachParent(reinterpret_cast<SpaceNode*>(model));
            void* const tail = NFS_OBJ(bss_009B0BC8, .field_04);
            unsigned char* const node = model + 0x10;
            At<void*>(tail, 0x0) = node;
            NFS_OBJ(bss_009B0BC8, .field_04) = node;
            At<void*>(node, 0x4) = tail;
            At<void*>(node, 0x0) = reinterpret_cast<void*>(NFS_AT(bss_009B0BC8));
        }
    }
    ::nfs::CodeAt<Member75d100Fn>(0x0074c650u)(at + 0x18);
}

// 0x00756890; original normal-only EH qualification is unchanged.
void NFS_THISCALL SpaceNode::SetParent(SpaceNode* entry, void* child) {
    void* const self = entry;
    auto* const spaceNode = static_cast<::nfs::world::SpaceNode*>(self);
    void* const previous = spaceNode->field_f0;
    if (child == previous) {
        return;
    }
    if (previous != nullptr) {
        void* const next = spaceNode->field_10;
        void* const back = spaceNode->field_14;
        At<void*>(back, 0x0) = next;
        At<void*>(next, 0x4) = back;
        spaceNode->field_f0 = nullptr;
        if (--At<unsigned>(previous, 0xe8) == 0u) {
            SpaceNode::DetachParent(static_cast<SpaceNode*>(previous));
            void* const tail = NFS_OBJ(bss_009B0BC8, .field_04);
            unsigned char* const node =
                static_cast<unsigned char*>(previous) + 0x10;
            At<void*>(tail, 0x0) = node;
            NFS_OBJ(bss_009B0BC8, .field_04) = node;
            At<void*>(node, 0x4) = tail;
            At<unsigned>(node, 0x0) = NFS_AT(bss_009B0BC8);
        }
    }
    if (child != nullptr) {
        ::nfs::world::SpaceNode::AppendChild(reinterpret_cast<::nfs::world::SpaceNode*>(child), self);
    }
}

// 0x007513a0; original normal-only EH qualification is unchanged.
void NFS_THISCALL SpaceNode::DetachParent(SpaceNode* entry) {
    void* const self = entry;
    auto* const obj = static_cast<SpaceNode*>(self);
    void* const parent = obj->field_f0;
    if (parent == nullptr) {
        return;
    }
    void* const next = obj->field_10;
    void* const previous = obj->field_14;
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
    obj->field_f0 = nullptr;
    ::nfs::world::SpaceNode::ReleaseReference(reinterpret_cast<::nfs::world::SpaceNode*>(parent));
}

// 0x00747760; original normal-only EH qualification is unchanged.
void NFS_THISCALL SpaceNode::DrainChildren(SpaceNode* entry) {
    void* const self = entry;
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x18;
    while (At<unsigned char*>(head, 0x0) != head) {
        unsigned char* const link = At<unsigned char*>(head, 0x0);
        unsigned char* const node = link != nullptr ? link - 0x10 : nullptr;
        unsigned char* const next = At<unsigned char*>(node, 0x10);
        unsigned char* const prev = At<unsigned char*>(node, 0x14);
        At<unsigned char*>(prev, 0x0) = next;
        At<unsigned char*>(next, 0x4) = prev;
        At<int>(node, 0xf0) = 0;
        ::nfs::world::SpaceNode::ReleaseReference(reinterpret_cast<::nfs::world::SpaceNode*>(self));
    }
}

// 0x00747730; original normal-only EH qualification is unchanged.
void NFS_THISCALL SpaceNode::DetachChild(SpaceNode* entry, void* node) {
    void* const self = entry;
    void* const next = At<void*>(node, 0x10);
    void* const previous = At<void*>(node, 0x14);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
    At<unsigned>(node, 0xf0) = 0u;
    ::nfs::world::SpaceNode::ReleaseReference(reinterpret_cast<::nfs::world::SpaceNode*>(self));
}

// 0x007593E0: original by-value flags; the pool pointer is read after Destroy.
SpaceNode* NFS_THISCALL SpaceNode::DeletePooled(SpaceNode* self, unsigned flags) {
    SpaceNode::Destroy(self);
    if ((flags & 1u) != 0u) {
        auto* const pool = *reinterpret_cast<memory::ObjPool**>(NFS_AT(bss_009B09B8));
        memory::ObjPool::ReleaseObjectTo(pool, self);
    }
    return self;
}
}  // namespace nfs::world

NFS_BIND_CODE(0x007592e0, nfs::world::SpaceNode::Initialize);
NFS_DIAGNOSTIC_CODE(0x007592e0, nfs::world::SpaceNode::Initialize);
NFS_BIND_CODE(0x007567f0, nfs::world::SpaceNode::Destroy);
NFS_DIAGNOSTIC_CODE(0x007567f0, nfs::world::SpaceNode::Destroy);
NFS_BIND_CODE(0x00756890, nfs::world::SpaceNode::SetParent);
NFS_DIAGNOSTIC_CODE(0x00756890, nfs::world::SpaceNode::SetParent);
NFS_BIND_CODE(0x007513a0, nfs::world::SpaceNode::DetachParent);
NFS_DIAGNOSTIC_CODE(0x007513a0, nfs::world::SpaceNode::DetachParent);
NFS_BIND_CODE(0x00747760, nfs::world::SpaceNode::DrainChildren);
NFS_DIAGNOSTIC_CODE(0x00747760, nfs::world::SpaceNode::DrainChildren);
NFS_BIND_CODE(0x00747730, nfs::world::SpaceNode::DetachChild);
NFS_DIAGNOSTIC_CODE(0x00747730, nfs::world::SpaceNode::DetachChild);
NFS_BIND_CODE(0x007593e0, nfs::world::SpaceNode::DeletePooled);
NFS_DIAGNOSTIC_CODE(0x007593e0, nfs::world::SpaceNode::DeletePooled);

NFS_BIND_CODE(0x0088b900, nfs::world::InitializeDeferredSpaceNodes);
NFS_DIAGNOSTIC_CODE(0x0088b900, nfs::world::InitializeDeferredSpaceNodes);
