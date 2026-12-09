#include "game/render/geometry/render_pools.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/sim/object_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/language/language_services.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/memory/pools/slotpool.h"
#include "game/world/roads/road_network.h"
#include "game/render/particles/emittergroup.h"
#include "game/race/parameters/race_parameters.h"
#include "game/frontend/loading/events.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/race/status/race_status.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/scenery/barrier_settings.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"

#include "game/memory/pools/objpool.h"

namespace nfs::render {
}  // namespace nfs::render

namespace nfs::attrib {
unsigned NFS_THISCALL GRacerInfo_ChooseRacerName(void* self);
}  // namespace nfs::race
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::race {
void NFS_THISCALL Construct_5e84d0(void* self);
}  // namespace nfs::race
namespace nfs::render {
void NFS_THISCALL Destroy_5094c0(void* self);
}  // namespace nfs::render
namespace nfs::world {
void NFS_THISCALL Destroy_753650(void* self);
}  // namespace nfs::world

// GRaceStatus, zGameplay.obj.

namespace nfs::race {
// Original entry: 0x005DBF00.
void RaceStatus::DisableBarriers() {
    ::nfs::world::SceneryGroupRegistry::ResetBarriersAndGroups();
    world::RoadNetwork::ResetBarriers();
    world::RoadNetwork::ResetRaceSegments();
}

// Original entry: 0x005E3030. EnterBin inlines the same conditional reset.
void NFS_THISCALL RaceStatus::ResetRoads(RaceStatus* status) {
    if (static_cast<volatile RaceStatus*>(status)->binBarriers != nullptr) {
        DisableBarriers();
    }
}

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Original entry: 0x005E3020.
void RaceStatus::EnableBinBarriers() {
    void* const barriers = binBarriers;
    if (barriers != nullptr) {
        world::BarrierScenerySettings::Apply(static_cast<attrib::CollectionHandle*>(barriers));
    }
}

namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// Original entry: 0x005E30A0. Registry end is reread after each callback.
using Clear5e30a0GetFn = void* NFS_THISCALL(void* self);
using Clear5e30a0TestFn = bool NFS_THISCALL(void* self);
using Clear5e30a0PlainFn = void NFS_THISCALL(void* self);

void RaceStatus::ClearRacers() {
    void* const self = this;
    void** entry = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(6u)));
    if (entry != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(6u))) +
                     Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(6u)))) {
        do {
            void* const racer = *entry;
            void* const object =
                Slot<Clear5e30a0GetFn>(racer, 0x4)(racer);
            if (object != nullptr &&
                !Slot<Clear5e30a0TestFn>(object, 0x24)(object)) {
                Slot<Clear5e30a0PlainFn>(object, 0x8)(object);
            }
            ++entry;
        } while (entry != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(6u))) +
                              Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(6u))));
    }
    racerCount = 0;
}

// Original entry: 0x005E8BA0. Clear the flag before the final float store;
// this timer keeps the intermediate elapsed value at x87 precision.

void RaceStatus::StopMasterTimer() {
    if (masterTimer.running != 0u) {
        const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
        masterTimer.running = 0u;
        masterTimer.accumulated = static_cast<float>(
            now - masterTimer.startedAt + masterTimer.accumulated);
        return;
    }
    masterTimer.running = 0u;
}

// Original entry: 0x005ED880.
int RaceStatus::IsLoading() {
    if (HasUnreadyAudible(this)) {
        return 1;
    }
    if (HasUnreadyRenderable(this)) {
        return 1;
    }
    if (!attrib::GameplayManager::AreStockCarsStopped(attrib::GameplayManager::Current())) {
        return 1;
    }
    return 0;
}

namespace {
using Flag5eea60Fn = unsigned char NFS_THISCALL(void* self);
using Event5eea60Fn = void*(unsigned size);

}  // namespace

// Original entry: 0x005EEA60. Preserve short-circuit order and repeated loading reads.
void RaceStatus::NotifyScriptWhenLoaded() {
    const bool pending =
        HasUnreadyAudible(this) || HasUnreadyRenderable(this) ||
        !attrib::GameplayManager::AreStockCarsStopped(attrib::GameplayManager::Current());
    void* const streamer = &::nfs::world::TrackStreamer::Current();
    const bool loading = world::TrackLoadingInProgress(streamer);
    void* const script = NFS_OBJ(copManagerPursuitFace);
    const bool busy =
        script != nullptr && Slot<Flag5eea60Fn>(script, 0x18)(script) != 0;
    if (pending || busy ||
        (loading && world::TrackStreamer::IsLoadPending(
             static_cast<world::TrackStreamer*>(streamer)) != 0)) {
        void* const event = ::nfs::Named<Event5eea60Fn>(&::nfs::memory::BumpAllocate)(0xcu);
        if (event != nullptr) {
            ::nfs::frontend::FadeScreenEvent::Construct(event, 0u);
        }
    }
    loadingNotificationArmed = 1;
}

namespace {
using PushFn_5f5c20 = void NFS_THISCALL(void* vector, const unsigned* value);

}  // namespace

// Original entry: 0x005F5C20. The vector consumes the address of a copied word.
void RaceStatus::AddCheckpoint(unsigned value) {
    void* const self = this;
    const unsigned copy = value;
    ::nfs::CodeAt<PushFn_5f5c20>(0x005f3a70u)(
        static_cast<unsigned char*>(self) + 0x19a8, &copy);
}

// Original entry: 0x005FE600. Count and remaining time are sampled for each record.
using Award5fe600RemainingFn = float NFS_THISCALL(void* status);

void RaceStatus::AwardBonusTime(float bonus) {
    void* const self = this;
    unsigned char* record = reinterpret_cast<unsigned char*>(racers) + 0x30;
    for (int index = 0; index < racerCount; ++index) {
        const float remaining =
            ::nfs::CodeAt<Award5fe600RemainingFn>(0x005fe090u)(
                Global<void*>(::nfs::race::PublishedRaceStatus::Address()));
        const unsigned count = At<unsigned>(record, 0x0);
        At<float>(record, 0x4 + count * 4u) = remaining;
        At<unsigned>(record, 0x0) = At<unsigned>(record, 0x0) + 1u;
        record += 0x194;
    }
    bonusTime = bonus + bonusTime;
}

namespace {
using Alloc5fe660Fn = void*(void* pool);
using Model5fe660Fn = void* NFS_THISCALL(void* self, unsigned key,
                                         unsigned third, unsigned fourth);
using Place5fe660Fn = void NFS_THISCALL(void* self, const float* matrix);
using This5fe660Fn = void NFS_THISCALL(void* self);
// 0x004FF180 answers in eax; the named seats drop it.
using Free5fe660Fn = void(void* pool, void* block);

}  // namespace

// Original entry: 0x005FE660. Model and emitters are released through distinct pools.
void RaceStatus::SetNextCheckpointPosition(void* trigger) {
    nextCheckpoint = trigger;
    unsigned char visible = 0;
    if (parameters != nullptr) {
        visible = static_cast<const RaceParameters*>(parameters)->CheckpointsVisible();
    }
    if (trigger != nullptr && visible != 0) {
        if (checkpointModel == nullptr) {
            void* const memory = reinterpret_cast<::nfs::memory::SlotPool*>(
                NFS_OBJ(worldModelPool))->Allocate();
            void* model = nullptr;
            if (memory != nullptr) {
                model = ::nfs::CodeAt<Model5fe660Fn>(0x0075a130u)(
                    memory, 0x738b1f9bu, 0u, 0u);
            }
            checkpointModel = model;
        }
        const float* const position =
            reinterpret_cast<const float*>(static_cast<unsigned char*>(
                                               trigger) +
                                           0x58);
        float matrix[16];
        matrix[0] = 1.0f;
        matrix[1] = 0.0f;
        matrix[2] = 0.0f;
        matrix[3] = 0.0f;
        matrix[4] = 0.0f;
        matrix[5] = 1.0f;
        matrix[6] = 0.0f;
        matrix[7] = 0.0f;
        matrix[8] = 0.0f;
        matrix[9] = 0.0f;
        matrix[10] = 1.0f;
        matrix[11] = 0.0f;
        matrix[12] = position[2];
        matrix[13] = -position[0];
        matrix[14] = position[1];
        matrix[15] = 1.0f;
        ::nfs::CodeAt<Place5fe660Fn>(0x005e29f0u)(checkpointModel,
                                                  matrix);
        void* const emitters = checkpointEmitters;
        if (emitters != nullptr) {
            reinterpret_cast<::nfs::render::EmitterGroup*>(emitters)->SetTransform(matrix);
        }
        return;
    }

    void* const model = checkpointModel;
    if (model != nullptr) {
        ::nfs::Named<This5fe660Fn>(&::nfs::world::Destroy_753650)(model);
        ::nfs::CodeAt<Free5fe660Fn>(0x00463ca0u)(NFS_OBJ(worldModelPool),
                                                 model);
    }
    checkpointModel = nullptr;
    if (checkpointEmitters == nullptr) {
        return;
    }
    reinterpret_cast<::nfs::render::EmitterGroup*>(checkpointEmitters)->ClearCompletionCallback();
    void* const emitters = checkpointEmitters;
    if (emitters != nullptr) {
        ::nfs::Named<This5fe660Fn>(&::nfs::render::Destroy_5094c0)(emitters);
        ::nfs::CodeAt<Free5fe660Fn>(0x00463ca0u)(Global<void*>(::nfs::render::kEmitterGroupPool.Address()),
                                                 emitters);
    }
    checkpointEmitters = nullptr;
}

namespace {

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// Original entry: 0x00601F90. Publish the count before reset and name callbacks.
void RaceStatus::AddRacer(void* driver) {
    void* const self = this;
    using ResetFn = void NFS_THISCALL(void* info);
    using NameFn = unsigned NFS_THISCALL(void* driver);

    const unsigned index = static_cast<unsigned>(racerCount);
    RacerInfo* const info = RacerAt(index);
    StoreWord(&racerCount, 0, index + 1u);
    ::nfs::Named<ResetFn>(&::nfs::race::Construct_5e84d0)(info);
    info->driver = driver;
    info->index = static_cast<unsigned>(racerCount) - 1u;
    if (RacerInfo::ChooseBossName(static_cast<RacerInfo*>(info))) {
        return;
    }
    void* game = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (game != nullptr && At<int>(game, 0x1964u) == 2) {
        const unsigned name =
            ::nfs::Named<NameFn>(&::nfs::attrib::GRacerInfo_ChooseRacerName)(info->driver);
        if (name != 0u) {
            info->displayName =
                ::nfs::frontend::FindOrFallback(name);
            return;
        }
    }
    RacerInfo::ChooseRandomName(info);
}

// 0x006021B0, 65 bytes (GRaceStatus::FinalizeRaceStats). Nothing when the
// status at 0x0091E000 has +0x1964 equal to 1. Otherwise each racer record
// (count at +0x1958 read once, signed; 0x194 bytes from +0x18) is
// finalized (0x006007B0, thiscall) and 0x005FF2E0 (thiscall, `ret 0x8`)
// is called with 2 and 0. Thiscall, bare `ret`.
void RaceStatus::FinalizeRaceStats(RaceStatus* status) {
    if (At<int>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1964) == 1) {
        return;
    }
    int count = status->racerCount;
    if (count > 0) {
        RacerInfo* record = status->racers;
        do {
            record->FinalizeRaceStatistics();
            ++record;
        } while (--count != 0);
    }
    status->AdjustPostRaceRating(2, nullptr);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e3030, nfs::race::RaceStatus::ResetRoads);
NFS_DIAGNOSTIC_CODE(0x005e3030, nfs::race::RaceStatus::ResetRoads);
