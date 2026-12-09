#include "game/world/triggers/world_publication.h"
#include "game/world/spatial/wgrid.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/world/collision/collision_grid_nodes.h"
#include "game/runtime/exit_registry.h"
#include "game/world/collision/collision_world_state.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/nodetraits.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace detail {
constinit containers::NodeList collisionGridNodes{};
}

void NFS_THISCALL Destroy_789550(void*);
namespace {
constexpr unsigned kCollisionGridNodeBytes = 0x48u;
__attribute__((force_align_arg_pointer, no_icf, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL DestroyCollisionGridNodeStorage(void* storage) {
    static_cast<containers::NodeList*>(storage)->DestroyDetachedStorage(kCollisionGridNodeBytes);
}
void ReleaseCollisionGridNodes() { DestroyCollisionGridNodeStorage(&CollisionGridNodes()); }
int InitializeCollisionGridNodes() {
    CollisionGridNodes().Initialize(kCollisionGridNodeBytes);
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseCollisionGridNodes);
}

void* ReadPointer(const void* address) {
    void* value;
    __builtin_memcpy(&value, address, sizeof value);
    return value;
}
void* ReadRoot(unsigned address) {
    return ReadPointer(reinterpret_cast<const void*>(address));
}
void ClearRoot(unsigned address) {
    const unsigned zero = 0;
    __builtin_memcpy(reinterpret_cast<void*>(address), &zero, sizeof zero);
}
}

void CollisionWorldState::ReleaseWorld(void* world) {
    if (world != nullptr) {
        Destroy_789550(world);
        memory::runtime::Release(world);
    }
}

void CollisionWorldState::ReleaseTreeHolder(void* holder) {
    if (holder != nullptr) {
        void* const tree = ReadPointer(static_cast<unsigned char*>(holder) + 0x08);
        if (tree != nullptr) {
            static_cast<stl::TreeOf<stl::Node18Stl>*>(tree)->Release<stl::Node18Stl>();
            memory::FastMem::Global().Free(tree, 0x0cu, nullptr);
        }
        memory::FastMem::Global().Free(holder, 0x10u, nullptr);
    }
}

// 78A060 and the 78A160 forwarding entry share this global shutdown protocol.
void CollisionWorldState::Shutdown() {
    void* const world = ::nfs::world::CollisionWorld().root;
    ReleaseWorld(world);
    // This snapshot precedes clearing the world root and survives holder cleanup.
    void* const holder = ReadRoot(NFS_AT(publishedWorldTriggerManager));
    ::nfs::world::CollisionWorld().root = nullptr;
    ReleaseTreeHolder(holder);
    ClearRoot(NFS_AT(publishedWorldTriggerManager));
    CollisionGridNodes().ClearDetached(kCollisionGridNodeBytes);
    WGrid::Shutdown();
}
} // namespace nfs::world

NFS_BIND_CODE(0x0078a060, nfs::world::CollisionWorldState::Shutdown);
NFS_DIAGNOSTIC_CODE(0x0078a060, nfs::world::CollisionWorldState::Shutdown);
NFS_BIND_CODE(0x0078a160, nfs::world::CollisionWorldState::Shutdown);
NFS_DIAGNOSTIC_CODE(0x0078a160, nfs::world::CollisionWorldState::Shutdown);

NFS_BIND_CODE(0x0077d350, nfs::world::DestroyCollisionGridNodeStorage);
NFS_DIAGNOSTIC_CODE(0x0077d350, nfs::world::DestroyCollisionGridNodeStorage);
NFS_BIND_CODE(0x0088d4c0, nfs::world::InitializeCollisionGridNodes);
NFS_DIAGNOSTIC_CODE(0x0088d4c0, nfs::world::InitializeCollisionGridNodes);
