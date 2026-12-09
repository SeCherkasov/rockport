#include "game/sim/cinematic_storage.h"
#include "game/sim/world_update_name.h"
#include "game/world/weather/rain_settings_storage.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/nis/nisactivity.h"

#include "core/original.h"
#include "core/opaque.h"
#include "game/memory/pools/fast_memory.h"
#include "game/sim/system.h"
#include "platform/runtime_cleanup.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs { unsigned HashString(const char*); }

namespace nfs::nis {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Subscribe = void*(void*, const void*, int, unsigned, int);
using NewNode = void*();
using Hash = unsigned(const char*);
using AccountBlock = void(void*, unsigned);
typedef unsigned RawWord __attribute__((may_alias));

void* Registry(NISActivity* activity) {
    const unsigned address = Opaque(reinterpret_cast<unsigned>(activity));
    return reinterpret_cast<void*>(address != 0u ? address + 0x10u : 0u);
}
struct FactoryLifetime {
    void* volatile allocated;
    NISActivity* result;
    volatile int stage;
};
void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<FactoryLifetime*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        CodeAt<AccountBlock>(0x004028c0u)(state.allocated, 0x410u);
    }
}
void ConstructAllocation(void* payload) {
    auto& state = *static_cast<FactoryLifetime*>(payload);
    state.allocated = memory::FastMem::Global().Allocate(0x410u, nullptr);
    state.stage = 0;
    auto* const allocated = static_cast<NISActivity*>(state.allocated);
    state.result = allocated != nullptr ? NISActivity::Initialize(allocated) : nullptr;
    state.stage = -1;
}
}  // namespace

void NISActivity::PublishTables(NISActivity& object) {
    object.activity.object.table = NFS_AT(rdata_008B0D60, 0xb8);
    object.activity.object.taskInterface.table = NFS_AT(rdata_008B0D60, 0xb0);
    object.activity.activityInterface.link.table = NFS_AT(rdata_008B0D60, 0x9c);
    object.activity.listener.table = NFS_AT(rdata_008B0D60, 0x80);
    object.firstInterface.table = NFS_AT(rdata_008B0D60, 0x18);
    object.secondInterface.table = NFS_AT(rdata_008B0D60, 0x10);
    object.vehicleCache.table = NFS_AT(rdata_008B0D60);
}

void NISActivity::ConstructMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const object = lifetime.object;
    volatile NISActivity& fields = *object;
    sim::SimActivity::Initialize(object, 3u);
    lifetime.stage = 0;

    sim::CinematicInterface::Initialize(&object->firstInterface, Registry(object));
    lifetime.stage = 1;
    sim::SequencerContextInterface::Initialize(&object->secondInterface, Registry(object));
    lifetime.stage = 2;
    sim::VehicleCacheInterface::Initialize(&object->vehicleCache, Registry(object));
    lifetime.stage = 3;

    PublishTables(*object);
    object->unknown64 = 0u;
    message::ActionQueue::Construct(&object->actions, 1u);
    lifetime.stage = 4;
    object->unknown2f4 = 0u;
    object->handler = reinterpret_cast<unsigned>(CodeAt<Subscribe>(0x006f0150u)(
        object, CodeAddress<const void*>(0x006ef530u), 0, 0x20d60dbfu, 0));
    fields.field_2fc = 0;
    object->loadedScene = 0;
    fields.unknown398 = 0;
    fields.field_39c = nullptr;
    fields.field_3a0 = 0;
    object->cameraTrack = 0;
    *reinterpret_cast<volatile RawWord*>(&fields.field_3a8) = 0x40800000u;

    auto* const node = static_cast<NISCarNode*>(Named<NewNode>(&::nfs::containers::AllocateSentinel_6efef0)());
    object->cars.head = node;
    node->isNil = 1u;
    auto* target = object->cars.head;
    target->parent = target;
    target = object->cars.head;
    target->left = target;
    target = object->cars.head;
    target->right = target;
    object->cars.count = 0;
    lifetime.stage = 5;

    fields.field_3b8 = nullptr;
    fields.field_3d4 = 1;
    fields.field_3d5 = 0;
    object->useCachedStartPosition = 0;
    fields.field_3dc = 0;
    object->scene = nullptr;
    fields.field_3e4 = 0;
    fields.pad_3e5[0] = 0;
    fields.pad_3e5[1] = 0;
    fields.pad_3e5[2] = 0;
    fields.field_3e8 = 0;
    fields.field_3f9 = 0;
    *reinterpret_cast<volatile RawWord*>(&fields.field_3fc) = 0;
    fields.field_404 = 0;
    object->unknown408 = 0;
    fields.sceneName[0] = 0;
    fields.secondarySceneName[0] = 0;
    fields.field_3e9 = 0;

    unsigned key = Named<Hash>(&nfs::HashString)(reinterpret_cast<const char*>(NFS_AT(worldUpdateName)));
    auto* const system = static_cast<sim::SimSystem*>(NFS_OBJ(bss_009885E0));
    void* const task = reinterpret_cast<void*>(system->AddTaskEncoded(
        &key, 0x3f800000u, reinterpret_cast<unsigned>(&object->activity.object.taskInterface), 0u, 0u));
    if (task != nullptr) {
        const unsigned count = object->activity.object.taskCount;
        object->activity.object.taskCount = count + 1u;
    }
    object->task = task;
    fields.field_400 = static_cast<const volatile unsigned&>(::nfs::world::RainUpdatesEnabled());
    lifetime.stage = -1;
}

NISActivity* NISActivity::Initialize(void* storage) {
    auto* const object = static_cast<NISActivity*>(storage);
    Lifetime lifetime{object, nullptr, -1, true};
    platform::RunWithRuntimeCleanup(ConstructMembers, ReleaseRemaining, &lifetime);
    return object;
}
NISActivity* NISActivity::Create() {
    if (Global<unsigned volatile>(::nfs::sim::CinematicDirectorAddress()) != 0u) return nullptr;
    FactoryLifetime lifetime{nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(ConstructAllocation, ReleaseAllocation, &lifetime);
    return lifetime.result;
}
}  // namespace nfs::nis
