#include "game/render/geometry/render_pools.h"
#include "game/world/render/world_model_storage.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/world/spatial/spacenode.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/world/render/world_model.h"
#include "game/render/models/scene_model.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/slotpool.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}
namespace nfs::sweep19 {
}

namespace nfs::world {

namespace {
template<class T> T& At(void* storage, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(storage) + offset);
}
void ReleaseRenderModel(void* model) {
    static_cast<render::SceneModel*>(model)->Release();
    memory::ObjPool::ReleaseObjectTo(reinterpret_cast<memory::ObjPool*>(render::ModelPoolSlot()), model);
}
}

void WorldModel::SetMatrix(const void* matrix) {
    if (matrix == nullptr) {
        hasTransform = 0;
        return;
    }
    void* const node = spaceNode;
    hasTransform = 1;
    if (node == nullptr) {
        math::CopyMatrix4x4_444fe0(transform, matrix);
        return;
    }
    math::CopyMatrix4x4_444fe0(static_cast<unsigned char*>(node) + 0x60, matrix);
    if (At<unsigned>(node, 0xf4) == 0)
        ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(node));
}

void WorldModel::Destroy() {
    void* const first = primaryModel;
    if (first != nullptr) ReleaseRenderModel(first);
    void* const second = secondaryModel;
    if (second != nullptr) ReleaseRenderModel(second);
    void* const node = spaceNode;
    if (node != nullptr) ::nfs::world::SpaceNode::ReleaseReference(reinterpret_cast<::nfs::world::SpaceNode*>(node));
    void* const heldNext = next;
    void* const heldPrevious = previous;
    At<void*>(heldPrevious, 0) = heldNext;
    At<void*>(heldNext, 4) = heldPrevious;
}

namespace {
void NFS_THISCALL DestroyRegisteredWorldModel(void* storage) {
    static_cast<WorldModel*>(storage)->Destroy();
}
__attribute__((force_align_arg_pointer, no_icf, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL DrainWorldModels(void* storage) {
    auto** const pool = reinterpret_cast<memory::ObjPool**>(&WorldModelPool());
    static_cast<containers::RingLinks*>(storage)->DrainPooled(&DestroyRegisteredWorldModel, pool);
}
void ReleaseWorldModelRegistry() { DrainWorldModels(&WorldModelRing()); }
int InitializeWorldModelRegistry() {
    containers::RingLinks::InitializeSentinel(&WorldModelRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseWorldModelRegistry);
}
}  // namespace

void WorldModel::CloseAll() {
    auto& ring = static_cast<volatile containers::RingLinks&>(WorldModelRing());
    void* const sentinel = &WorldModelRing();
    auto* model = static_cast<WorldModel*>(ring.next);
    while (model != sentinel) {
        if (model == nullptr) continue;
        model->Destroy();
        memory::ObjPool::ReleaseObjectTo(reinterpret_cast<memory::ObjPool*>(WorldModelPool()), model);
        model = static_cast<WorldModel*>(ring.next);
    }
    auto* const pool = WorldModelPool();
    memory::SlotPoolManager::Current().Destroy(pool);
    WorldModelPool() = nullptr;
}

void NFS_THISCALL Destroy_753650(void* self) {
    static_cast<WorldModel*>(self)->Destroy();
}
}  // namespace nfs::world

namespace nfs::race {
void NFS_THISCALL SetMatrix_5e29f0(void* self, const void* matrix) {
    static_cast<world::WorldModel*>(self)->SetMatrix(matrix);
}
}
namespace nfs::sweep19 {
void CloseWorldModels() { world::WorldModel::CloseAll(); }
}

NFS_BIND_CODE(0x005e29f0, nfs::race::SetMatrix_5e29f0);
NFS_DIAGNOSTIC_CODE(0x005e29f0, nfs::race::SetMatrix_5e29f0);
NFS_BIND_CODE(0x00753650, nfs::world::Destroy_753650);
NFS_DIAGNOSTIC_CODE(0x00753650, nfs::world::Destroy_753650);
NFS_BIND_CODE(0x00757710, nfs::sweep19::CloseWorldModels);
NFS_DIAGNOSTIC_CODE(0x00757710, nfs::sweep19::CloseWorldModels);

NFS_BIND_CODE(0x00758930, nfs::world::DrainWorldModels);
NFS_DIAGNOSTIC_CODE(0x00758930, nfs::world::DrainWorldModels);
NFS_BIND_CODE(0x0088c590, nfs::world::InitializeWorldModelRegistry);
NFS_DIAGNOSTIC_CODE(0x0088c590, nfs::world::InitializeWorldModelRegistry);
