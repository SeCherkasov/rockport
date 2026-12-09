#include "game/net/sessions/online_manager_storage.h"
#include "game/sim/activity_type_names.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/sim/activity_names.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/world/roads/trackstreamer.h"
#include "game/sim/online_world_loading.h"

#include "core/original.h"
#include "game/frontend/manager/manager.h"
#include "game/sim/object_index_lifetime.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
bool Test_525b20(unsigned char allow);
}
namespace nfs::world {
void NFS_THISCALL FinishStageThree_741360(void* self);
void NFS_THISCALL CreatePlayersAndCars_6f2850(void* self, const float* start);
unsigned char NFS_THISCALL StateAllows_734fe0(void* self);
}

namespace nfs::sim {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct __attribute__((may_alias)) ActivityFactory {
    volatile unsigned key;
    volatile unsigned callback;
    ActivityFactory* volatile next;
};
static_assert(sizeof(ActivityFactory) == 12);
static_assert(offsetof(ActivityFactory, callback) == 4);

void StartActivity(const char* name) {
    const unsigned key = HashString(name);
    auto* factory = *reinterpret_cast<ActivityFactory* volatile*>(
        NFS_AT(bss_0092C668));
    while (factory != nullptr) {
        if (factory->key == key) {
            // 6F2DA0 and its three copies initialize exactly three words of
            // a four-word outgoing packet. Do not invent a fourth zero or
            // pass an indeterminate C++ value. Fetch the callback after stores.
            asm volatile(
                "sub $16,%%esp\n\t"
                "mov %%esp,%%eax\n\t"
                "movl $0,(%%esp)\n\t"
                "movl $0,4(%%esp)\n\t"
                "movl $0,8(%%esp)\n\t"
                "mov %[factory],%%ecx\n\t"
                "call *4(%%ecx)\n\t"
                "add $16,%%esp"
                : : [factory] "r"(factory)
                : "eax", "ecx", "edx", "cc", "memory");
            return;
        }
        factory = factory->next;
    }
}

OnlineGameWorld* GameFor(OnlineWorldLoading* loading) {
    return reinterpret_cast<OnlineGameWorld*>(
        reinterpret_cast<unsigned>(loading) - offsetof(OnlineGameWorld, loading));
}
}  // namespace

void OnlineGameWorld::OnWorldLoaded() {
    // The creation packet starts just beyond this known prefix at +0x6C.
    world::CreatePlayersAndCars_6f2850(this,
        reinterpret_cast<const float*>(reinterpret_cast<unsigned>(this) + 0x6c));
    StartActivity(reinterpret_cast<const char*>(NFS_AT(gameplayActivityName)));
    StartActivity(reinterpret_cast<const char*>(NFS_AT(pathFinderActivityName)));
    StartActivity(reinterpret_cast<const char*>(activity_names::Gps.Address()));
    StartActivity(reinterpret_cast<const char*>(activity_names::NisListener.Address()));
}

int OnlineWorldLoading::AdvanceWorld() {
    switch (phase) {
    case 0:
        if (world::TrackLoadingInProgress(
                &::nfs::world::TrackStreamer::Current())) return 1;
        GameFor(this)->OnWorldLoaded();
        phase = 1;
        return 1;
    case 1:
        if (SimulationObjectIndexSlots::AnyBusy()) return 1;
        phase = 2;
        world::FinishStageThree_741360(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)));
        return 1;
    case 2:
        return NFS_OBJ(onlineManagerStorage, .field_00) == 5 ? 3 : 1;
    default:
        return 1;
    }
}

bool OnlineWorldLoading::CanShowResults() {
    if (world::StateAllows_734fe0(NFS_OBJ(onlineManagerStorage, .field_04)) == 0) return false;
    if (!frontend::NameExists_516b50(NFS_OBJ(publishedFrontendController),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089E778)))) return false;
    if (frontend::FEManager::Current() == nullptr) return false;
    return frontend::Test_525b20(1u);
}

int OnlineWorldLoading::Step(int state) {
    if (state == 0) return phase == 2 ? 0 : 1;
    if (state == 1) return AdvanceWorld();
    if (state == 3 && CanShowResults()) return 4;
    return state;
}

}  // namespace nfs::sim
