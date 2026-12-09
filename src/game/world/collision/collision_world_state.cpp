#include "game/world/triggers/world_publication.h"
#include "game/world/spatial/wgrid.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/world/collision/collider_registry.h"
#include "game/world/collision/wcollisionpack.h"
#include "game/world/collision/collision_world_state.h"
#include "game/world/collision/wcollider.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstddef>

// Accepted operations retain their existing contracts and implementations.
namespace nfs::stl { void NFS_THISCALL EraseSubtree_779ea0(void*, void*); }
namespace nfs::attrib { void WGrid_Init(void*); }
namespace nfs::world {
namespace detail {
constinit CollisionWorldPublication collisionWorldPublication{};
}  // namespace detail

namespace {
static_assert(sizeof(unsigned) == 4);
static_assert(sizeof(void*) == 4);

template <class T>
T* ReadPointer(unsigned address) {
    return *reinterpret_cast<T* volatile*>(address);
}

struct __attribute__((may_alias)) CollisionTreeNode {
    CollisionTreeNode* volatile left;
    CollisionTreeNode* volatile parent;
    CollisionTreeNode* volatile right;
};
struct __attribute__((may_alias)) CollisionTree {
    unsigned unk_00;
    CollisionTreeNode* volatile head;
    volatile unsigned size;
};
static_assert(offsetof(CollisionTreeNode, parent) == 4);
static_assert(offsetof(CollisionTreeNode, right) == 8);
static_assert(offsetof(CollisionTree, head) == 4);
static_assert(offsetof(CollisionTree, size) == 8);
}  // namespace

void CollisionWorldState::RestoreGridSnapshot() {
    const void* const saved = ::nfs::world::VolatileCollisionWorld().savedImage;
    if (saved == nullptr) return;
    const unsigned bytes = ::nfs::world::VolatileCollisionWorld().snapshotBytes;
    void* const current = ::nfs::world::VolatileCollisionWorld().liveImage;
    CopyBlock(current, saved, bytes);
}

void CollisionWorldState::EmptyCollisionTree() {
    unsigned char* const owner = ReadPointer<unsigned char>(NFS_AT(publishedWorldTriggerManager));
    CollisionTree* const tree = *reinterpret_cast<CollisionTree* volatile*>(owner + 8);
    CollisionTreeNode* const incomingHead = tree->head;
    nfs::stl::EraseSubtree_779ea0(tree, incomingHead->parent);

    // The tree is retained, while each head link is taken afresh after cleanup.
    CollisionTreeNode* const parentHead = tree->head;
    parentHead->parent = parentHead;
    CollisionTreeNode* const leftHead = tree->head;
    tree->size = 0;
    leftHead->left = leftHead;
    CollisionTreeNode* const rightHead = tree->head;
    rightHead->right = rightHead;

    unsigned char* const refreshedOwner = ReadPointer<unsigned char>(NFS_AT(publishedWorldTriggerManager));
    *static_cast<volatile unsigned char*>(refreshedOwner) = 1;
}

void CollisionWorldState::RebuildGrid() {
    WGrid::Shutdown();
    nfs::attrib::WGrid_Init(
        static_cast<void* const volatile&>(PublishedWGrid().sourceChunk));
}

// 782BE0: restore the saved world image before rebuilding the grid over it.
void CollisionWorldState::Restart() {
    RestoreGridSnapshot();
    EmptyCollisionTree();
    RebuildGrid();
}

void CollisionWorldState::FlagInstancePacks(void* /*instanceContext*/) {
    for (unsigned offset = 0; offset != 0x1000; offset += 4) {
        unsigned char* const table = ::nfs::world::VolatileCollisionWorld().instancePackTable;
        void* const pack = *reinterpret_cast<void* volatile*>(table + offset);
        WCollisionPack::FlagInstanceSurfaces(pack);
    }
}

void CollisionWorldState::ClearRegisteredColliders() {
    const auto& descriptor = static_cast<const volatile array::Array&>(WorldColliderRegistry().descriptor);
    const unsigned first = reinterpret_cast<unsigned>(descriptor.data);
    const unsigned count = static_cast<unsigned>(descriptor.count);
    const unsigned end = first + (count << 2);
    for (unsigned cursor = first; cursor != end; cursor += 4) {
        auto* const slot = reinterpret_cast<volatile unsigned*>(cursor);
        auto* const incoming = reinterpret_cast<WCollider*>(*slot);
        incoming->Clear();
        auto* const refreshed = reinterpret_cast<WCollider*>(*slot);
        static_cast<volatile WCollider*>(refreshed)->field_80 = 0;
    }
}

// 782C60: the original receiver is retained only for the instance-pack calls.
void NFS_THISCALL CollisionWorldState::Reset(void* instanceContext) {
    FlagInstancePacks(instanceContext);
    ClearRegisteredColliders();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00782be0, nfs::world::CollisionWorldState::Restart);
NFS_DIAGNOSTIC_CODE(0x00782be0, nfs::world::CollisionWorldState::Restart);
NFS_BIND_CODE(0x00782c60, nfs::world::CollisionWorldState::Reset);
NFS_DIAGNOSTIC_CODE(0x00782c60, nfs::world::CollisionWorldState::Reset);
