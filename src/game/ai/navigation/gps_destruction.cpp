#include "game/render/geometry/render_pools.h"
#include "game/ai/navigation/current_gps.h"
#include "game/ai/legacy/gps.h"
#include "game/memory/legacy/memory.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/render/models/scene_model.h"
#include "game/sim/activity.h"
#include "game/sim/object.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep13 {
void NFS_THISCALL WRoadNav_CancelPathFinding(void* self);
void NFS_THISCALL Destructor_76e220(void* self);
}

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
using Plain = void NFS_THISCALL(void*);
using ReleaseModel = void(void*, void*);

volatile Word& WordAt(void* storage, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(storage) + offset);
}
void* Part(void* storage, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(storage) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct Destruction {
    Gps* gps;
    volatile int stage;
};
void ReleaseRemainingBases(void* payload) {
    auto& destruction = *static_cast<Destruction*>(payload);
    // FuncInfo 0x008C94D8: navigator -> singleton part -> activity.
    // Disarm each credit before its call, including an exceptional exit.
    if (destruction.stage == 2) {
        destruction.stage = 1;
        Named<Plain>(&sweep13::Destructor_76e220)(Part(destruction.gps, 0x78u));
    }
    if (destruction.stage == 1) {
        destruction.stage = 0;
        Gps::ClearCurrent();
    }
    if (destruction.stage == 0) {
        destruction.stage = -1;
        reinterpret_cast<sim::SimActivity*>(destruction.gps)->Destroy();
    }
}

void DestroyResources(void* payload) {
    auto& destruction = *static_cast<Destruction*>(payload);
    Gps* const gps = destruction.gps;
    WordAt(gps, 0u) = NFS_AT(rdata_008911CC, 0x38);
    WordAt(gps, 8u) = NFS_AT(rdata_008911CC, 0x30);
    WordAt(gps, 0x2cu) = NFS_AT(rdata_008911CC, 0x1c);
    WordAt(gps, 0x38u) = NFS_AT(rdata_008911CC);
    void* const navigator = Part(gps, 0x78u);
    destruction.stage = 2;
    Named<Plain>(&sweep13::WRoadNav_CancelPathFinding)(navigator);
    reinterpret_cast<sim::SimObject*>(gps)->RemoveTask(
        reinterpret_cast<const void*>(gps->taskKeyWord));

    // RemoveTask may change the model slot. Once loaded, the model remains
    // held across Release; the pool itself is read after that callback.
    void* const model = reinterpret_cast<void*>(WordAt(gps, 0x64u));
    if (model != nullptr) {
        static_cast<render::SceneModel*>(model)->Release();
        void* const pool = Global<void*>(::nfs::render::kModelPool.Address());
        CodeAt<ReleaseModel>(0x00463ca0u)(pool, model);
    }
    WordAt(gps, 0x64u) = 0u;
    destruction.stage = 1;
    Named<Plain>(&sweep13::Destructor_76e220)(navigator);
    Gps::ClearCurrent();
    destruction.stage = -1;
    reinterpret_cast<sim::SimActivity*>(gps)->Destroy();
}
}  // namespace

// 0x0040E720: the unwind entries at 0x00867C7E and 0x0086807A
// supply an ECX subobject, but the callee never reads it.
void Gps::ClearCurrent() { PublishedGpsSlot() = nullptr; }

void Gps::Destroy() {
    Destruction destruction{this, -1};
    platform::RunWithRuntimeCleanup(DestroyResources, ReleaseRemainingBases, &destruction);
}

Gps* Gps::ReleaseStorage(Gps* gps, const volatile unsigned char& flags) {
    // The raw deleting entry calls Destroy first, then borrows its original
    // S4 byte here. Keep this static so a member call cannot erase the null gate.
    if ((flags & 1u) != 0u && gps != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, gps, 0x378u, nullptr);
    }
    return gps;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0040e720, nfs::ai::Gps::ClearCurrent);
NFS_DIAGNOSTIC_CODE(0x0040e720, nfs::ai::Gps::ClearCurrent);
