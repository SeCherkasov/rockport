#include "game/math/vectors/vector_transform.h"
#include "game/world/spatial/spacenode.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

namespace nfs::sweep06 {
void Shuffle_45ecf0(void*, void*, void*);
using Shuffle_45ecf0Fn = void(void*, void*, void*);
}
namespace nfs::math { void CopyMatrix4x4_444fe0(void*, const void*); }

namespace nfs::world {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
inline void* Member(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
inline long double Wide(float value) { return value; }
// Retain the existing explicit binary32 store points.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}
using CopyMatrixFn = void(void*, const void*);
using Service747950DeleteFn = void* NFS_THISCALL(void*, int);
}  // namespace

const math::Matrix4* NFS_THISCALL SpaceNode::WorldPlacement(SpaceNode* entry) {
    if (entry->worldPlacementDirty != 0) UpdateWorldPlacement(entry);
    return reinterpret_cast<const math::Matrix4*>(
        reinterpret_cast<unsigned char*>(entry) + 0x20u);
}

// 0x007476f0; inherited normal-only EH qualification.
void NFS_THISCALL SpaceNode::AppendChild(SpaceNode* entry, void* child) {
    void* const self = entry;
    void* eax = (child != nullptr) ? static_cast<void*>(static_cast<unsigned char*>(child) + 0x10)
                                    : nullptr;
    void* old_tail = At<void*>(self, 0x1C);
    At<void*>(old_tail, 0) = eax;
    void* sentinel_field = static_cast<unsigned char*>(self) + 0x18;
    At<void*>(self, 0x1C) = eax;
    At<void*>(eax, 4) = old_tail;
    At<void*>(eax, 0) = sentinel_field;
    At<void*>(child, 0xF0) = self;
    At<unsigned>(self, 0xE8) += 1;
}

// 0x007513d0; inherited normal-only EH qualification.
void NFS_THISCALL SpaceNode::ReleaseReference(SpaceNode* entry) {
    void* const self = entry;
    auto* const spaceNode = static_cast<::nfs::world::SpaceNode*>(self);
    if (--spaceNode->field_e8 != 0u) {
        return;
    }
    void* const parent = spaceNode->field_f0;
    if (parent != nullptr) {
        void* const next = spaceNode->field_10;
        void* const previous = spaceNode->field_14;
        At<void*>(previous, 0x0) = next;
        At<void*>(next, 0x4) = previous;
        spaceNode->field_f0 = nullptr;
        ::nfs::world::SpaceNode::ReleaseReference(reinterpret_cast<::nfs::world::SpaceNode*>(parent));
    }
    void* const tail = NFS_OBJ(bss_009B0BC8, .field_04);
    unsigned char* const node = static_cast<unsigned char*>(self) + 0x10;
    At<void*>(tail, 0x0) = node;
    NFS_OBJ(bss_009B0BC8, .field_04) = node;
    At<void*>(node, 0x4) = tail;
    At<unsigned>(node, 0x0) = NFS_AT(bss_009B0BC8);
}

// 0x007477a0; inherited normal-only EH qualification.
void NFS_THISCALL SpaceNode::MarkSubtreeDirty(SpaceNode* entry) {
    void* const self = entry;
    auto* const node = static_cast<::nfs::world::SpaceNode*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    unsigned char* const head = at + 0x18;
    At<int>(self, 0xf4) = 1;
    unsigned char* const first = node->field_18;
    unsigned char* child = first != nullptr ? first - 0x10 : nullptr;
    unsigned char* const end = head != nullptr ? head - 0x10 : nullptr;
    while (child != end) {
        if (At<int>(child, 0xf4) == 0) {
            ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(child));
        }
        unsigned char* const next = At<unsigned char*>(child, 0x10);
        child = next != nullptr ? next - 0x10 : nullptr;
    }
}

// 0x007477f0; inherited normal-only EH qualification.
// Four-word provider scratch remains in this public frame. Parentless float
// copies retain the prior source policy; native sNaN/fenv equivalence is open.
void NFS_THISCALL SpaceNode::UpdateWorldPlacement(SpaceNode* entry) {
    void* const self = entry;
    auto* const node = static_cast<::nfs::world::SpaceNode*>(self);
    void* parent = node->field_f0;
    if (parent == nullptr) {
        // 0x00747900.
        ::nfs::Named<CopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0)(Member(self, 0x20u),
                                                 Member(self, 0x60u));
        const float y = node->field_b4;
        const float z = node->field_b8;
        node->field_a0 = node->field_b0;
        node->field_a4 = y;
        node->field_a8 = z;
        At<unsigned>(self, 0xf4u) = 0u;
        return;
    }

    // 0x0074780B.
    if (At<unsigned>(parent, 0xf4u) != 0u) {
        ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(parent));
    }
    ::nfs::Named<::nfs::sweep06::Shuffle_45ecf0Fn>(&::nfs::sweep06::Shuffle_45ecf0)(
        Member(self, 0x20u), Member(parent, 0x20u), Member(self, 0x60u));

    // 0x00747847. Four words: D3DXVec3Transform fills the fourth with 1.0f.
    float carried[4];
    parent = node->field_f0;
    if (At<unsigned>(parent, 0xf4u) != 0u) {
        ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(parent));
    }
    ::nfs::math::eMulVector3(
        carried, Member(parent, 0x20u), &node->field_b0);

    // 0x00747876.
    parent = node->field_f0;
    if (At<unsigned>(parent, 0xf4u) != 0u) {
        ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(parent));
    }
    const float offset_x = Narrow(Wide(carried[0]) - At<float>(parent, 0x50u));
    const float offset_y = Narrow(Wide(carried[1]) - At<float>(parent, 0x54u));
    const float offset_z = Narrow(Wide(carried[2]) - At<float>(parent, 0x58u));
    carried[0] = offset_x;
    carried[1] = offset_y;
    carried[2] = offset_z;

    // 0x007478B6.
    parent = node->field_f0;
    if (At<unsigned>(parent, 0xf4u) != 0u) {
        ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(parent));
    }
    const float world_x = Narrow(Wide(carried[0]) + At<float>(parent, 0xa0u));
    const float world_y = Narrow(Wide(carried[1]) + At<float>(parent, 0xa4u));
    const float world_z = Narrow(Wide(carried[2]) + At<float>(parent, 0xa8u));
    node->field_a0 = world_x;
    node->field_a4 = world_y;
    node->field_a8 = world_z;
    At<unsigned>(self, 0xf4u) = 0u;
}

// 0x00747950; inherited normal-only EH qualification.
void SpaceNode::ServiceDeferredDeletes() {
    void* const end = reinterpret_cast<void*>(NFS_AT(bss_009B0BC8));
    void* node = NFS_OBJ(bss_009B0BC8, .field_00);
    while (node != end) {
        void* const next = At<void*>(node, 0x0);
        void* const previous = At<void*>(node, 0x4);
        At<void*>(previous, 0x0) = next;
        At<void*>(next, 0x4) = previous;
        void* const object = static_cast<unsigned char*>(node) - 0x10;
        if (object != nullptr) {
            Slot<Service747950DeleteFn>(object, 0x0)(object, 1);
        }
        node = NFS_OBJ(bss_009B0BC8, .field_00);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007476f0, nfs::world::SpaceNode::AppendChild);
NFS_DIAGNOSTIC_CODE(0x007476f0, nfs::world::SpaceNode::AppendChild);
NFS_BIND_CODE(0x007513d0, nfs::world::SpaceNode::ReleaseReference);
NFS_DIAGNOSTIC_CODE(0x007513d0, nfs::world::SpaceNode::ReleaseReference);
NFS_BIND_CODE(0x007477a0, nfs::world::SpaceNode::MarkSubtreeDirty);
NFS_DIAGNOSTIC_CODE(0x007477a0, nfs::world::SpaceNode::MarkSubtreeDirty);
NFS_BIND_CODE(0x007477f0, nfs::world::SpaceNode::UpdateWorldPlacement);
NFS_DIAGNOSTIC_CODE(0x007477f0, nfs::world::SpaceNode::UpdateWorldPlacement);
NFS_BIND_CODE(0x00747950, nfs::world::SpaceNode::ServiceDeferredDeletes);
NFS_DIAGNOSTIC_CODE(0x00747950, nfs::world::SpaceNode::ServiceDeferredDeletes);

NFS_BIND_CODE(0x00446510, nfs::world::SpaceNode::WorldPlacement);
NFS_DIAGNOSTIC_CODE(0x00446510, nfs::world::SpaceNode::WorldPlacement);
