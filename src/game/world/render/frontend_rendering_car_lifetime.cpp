#include "game/render/geometry/render_pools.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/render/models/scene_model.h"
#include "game/frontend/legacy/frontendrenderingcar.h"
#include "game/car/render/car_render_info_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
containers::RingLinks* SharedRenderingCarRing() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(frontendRenderingCarRing));
}

using PoolFree759140Fn = void(void* pool, void* block);

void NFS_THISCALL ReleaseRenderingCars(containers::RingLinks* ring) {
    auto* const head = static_cast<volatile containers::RingLinks*>(ring);
    for (void* node = head->next; node != ring; node = head->next) {
        auto* const links = static_cast<volatile containers::RingLinks*>(node);
        void* const previous = links->previous;
        void* const next = links->next;
        static_cast<volatile containers::RingLinks*>(previous)->next = next;
        static_cast<volatile containers::RingLinks*>(next)->previous = previous;
        FrontEndRenderingCar::Destroy(static_cast<FrontEndRenderingCar*>(node));
        memory::runtime::Release(node);
    }
}

void ReleaseSharedRenderingCars() { ReleaseRenderingCars(SharedRenderingCarRing()); }

int InitializeSharedRenderingCars() {
    containers::RingLinks::InitializeSentinel(SharedRenderingCarRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSharedRenderingCars);
}
}  // namespace

// 0x00759140, 100 bytes. Destroys and frees the
// render info (+0x318) and the model (+0x570, back to the pool at
// 0x00915FB4), then unlinks itself from its list. thiscall, ret.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL FrontEndRenderingCar::Destroy(FrontEndRenderingCar* self) {
    void* const info = At<void*>(self, 0x318u);
    if (info != nullptr) {
        ::nfs::car::DestroyCarRenderInfo(info);
        ::nfs::memory::runtime::Release(info);
        At<void*>(self, 0x318u) = nullptr;
    }
    auto* const model = At<render::SceneModel*>(self, 0x570u);
    if (model != nullptr) {
        model->Release();
        ::nfs::CodeAt<PoolFree759140Fn>(0x00463ca0u)(
            *OpaqueAt<void*>(::nfs::render::kModelPool.Address()), model);
        At<render::SceneModel*>(self, 0x570u) = nullptr;
    }
    void* const next = At<void*>(self, 0x0u);
    void* const prev = At<void*>(self, 0x4u);
    At<void*>(prev, 0x0u) = next;
    At<void*>(next, 0x4u) = prev;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00759140, nfs::frontend::FrontEndRenderingCar::Destroy);
NFS_DIAGNOSTIC_CODE(0x00759140, nfs::frontend::FrontEndRenderingCar::Destroy);

NFS_BIND_CODE(0x0075c400, nfs::frontend::ReleaseRenderingCars);
NFS_DIAGNOSTIC_CODE(0x0075c400, nfs::frontend::ReleaseRenderingCars);
NFS_BIND_CODE(0x0088b790, nfs::frontend::InitializeSharedRenderingCars);
NFS_DIAGNOSTIC_CODE(0x0088b790, nfs::frontend::InitializeSharedRenderingCars);
