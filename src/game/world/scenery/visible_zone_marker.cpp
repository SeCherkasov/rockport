#include "game/render/geometry/render_pools.h"
#include "game/world/scenery/visible_zone_marker.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/slotpool.h"
#include "game/render/models/scene_model.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::str {
unsigned Hash(const char* text);
}

namespace nfs::world {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
render::SceneModel* volatile& CurrentModel() {
    return Global<render::SceneModel*>(NFS_AT(bss_009A3A6C));
}
memory::SlotPool* CurrentPool() {
    return Global<memory::SlotPool*>(::nfs::render::kModelPool.Address());
}

struct InitializeOperation {
    render::SceneModel* model;
    volatile bool completed;
};

void PrepareAndPublish(void* payload) {
    auto& operation = *static_cast<InitializeOperation*>(payload);
    auto* const model = operation.model;
    if (model) {
        const unsigned key = str::Hash(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B2AD8)));
        model->ResetBinding();
        model->Initialize(key);
    }
    CurrentModel() = model;
    // RuntimeCleanup also invokes cleanup after normal completion. The native
    // allocation credit only frees a model when preparation did not complete.
    operation.completed = true;
}

void ReleaseUnpublished(void* payload) {
    auto& operation = *static_cast<InitializeOperation*>(payload);
    if (!operation.completed) {
        // Native 880510 -> 405F30 reloads the pool when unwinding; it does not
        // destroy the partially prepared model or retain the allocating pool.
        CurrentPool()->objects.ReleaseObject(operation.model);
    }
}
} // namespace

void VisibleZoneMarker::Initialize() {
    if (CurrentModel()) return;
    auto* const model = static_cast<render::SceneModel*>(CurrentPool()->Allocate());
    InitializeOperation operation{model, false};
    platform::RunWithRuntimeCleanup(PrepareAndPublish, ReleaseUnpublished, &operation);
}

void VisibleZoneMarker::Shutdown() {
    auto* const held = CurrentModel();
    if (held) {
        held->Release();
        // Release can call back into resource ownership: read the pool after it.
        CurrentPool()->objects.ReleaseObject(held);
    }
    CurrentModel() = nullptr;
    // Native diagnostic calls to 4624A0 consume no data and have no effects.
}
} // namespace nfs::world

NFS_BIND_CODE(0x00728f60, nfs::world::VisibleZoneMarker::Initialize);
NFS_DIAGNOSTIC_CODE(0x00728f60, nfs::world::VisibleZoneMarker::Initialize);
NFS_BIND_CODE(0x00728fe0, nfs::world::VisibleZoneMarker::Shutdown);
NFS_DIAGNOSTIC_CODE(0x00728fe0, nfs::world::VisibleZoneMarker::Shutdown);
