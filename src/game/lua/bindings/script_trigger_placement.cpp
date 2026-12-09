#include "game/net/sessions/online_manager_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/world/roads/trackstreamer.h"
#include "game/race/status/race_publication.h"
#include "game/lua/bindings/script_trigger_placement.h"
#include "game/lua/bindings/gameplay_activity_requests.h"
#include "game/race/parameters/race_parameters.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/sim/world.h"
#include "game/runtime/frame.h"
#include "game/math/legacy/rawmath.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

// Existing providers: only their already established argument/return contracts
// are used here; navigation, race records and the interface index remain theirs.
namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void*);
void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned);
void NFS_THISCALL StoreTwoTriples_5dc750(void*, const void*, const void*);
}
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::lua {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawFloat = float __attribute__((may_alias));
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(object) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = Field<void*>(object, 0);
    return Field<Fn*>(table, offset);
}
struct __attribute__((may_alias)) TriggerPlacement {
    unsigned char unk_00[0x28];
    float position[3];
    float direction[3];
};
static_assert(offsetof(TriggerPlacement, position) == 0x28);
static_assert(offsetof(TriggerPlacement, direction) == 0x34);
struct __attribute__((may_alias)) InterfaceOwner {
    void* table;
    void* interfaces;
};
static_assert(offsetof(InterfaceOwner, interfaces) == 4);
struct __attribute__((may_alias)) RacerPlacementRecord { unsigned key; };
struct __attribute__((may_alias)) ObjectIndexEntry { unsigned key; void* object; };
static_assert(sizeof(ObjectIndexEntry) == 8);
using GetObject = void* NFS_THISCALL(void*);
using GetPoint = void* NFS_THISCALL(void*, void*);
using Place = void NFS_THISCALL(void*, const void*, const void*);

void* CurrentRace() { return Global<void*>(::nfs::race::PublishedRaceStatus::Address()); }
void* FindPlacementInterface(void* object) {
    auto* const owner = static_cast<volatile InterfaceOwner*>(object);
    return stl::SortedFindValue8(owner->interfaces, CodeAddress(0x004040e0u));
}
void* FindRacerObject(unsigned key) {
    if (key == 0) return nullptr;
    // Native count is captured before the base, and the end wraps in 32 bits.
    const unsigned count = Global<unsigned>(NFS_AT(bss_0092FEB0,
        __builtin_offsetof(copy::Bss_0092FEB0, count_0C)));
    void* const begin = Global<void*>(NFS_AT(bss_0092FEB0,
        __builtin_offsetof(copy::Bss_0092FEB0, field_04)));
    const void* const end = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(begin) + count * 8u);
    auto* const entry = static_cast<volatile ObjectIndexEntry*>(
        stl::FindPairByKey_5d51f0(begin, end, key));
    return entry != nullptr ? entry->object : nullptr;
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
} // namespace

struct ScriptTriggerPlacement::LanePlacement {
    world::WRoadNav probe;
    unsigned remapped[3];
    unsigned heading[3];
    unsigned backward;
    unsigned forward;
    bool odd;
};

void ScriptTriggerPlacement::WarpPlayer(void* trigger) {
    auto* const destination = static_cast<TriggerPlacement*>(trigger);
    const float* const position = destination->position;
    const float* const direction = destination->direction;
    if (static_cast<unsigned char>(race::Pending_735620(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)))) == 0) {
        Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b1)) = 0;
        sim::SimulationWorld::SetStreamingPosition(position, false);
        void* const streamer = &::nfs::world::TrackStreamer::Current();
        if (world::TrackLoadingInProgress(streamer)) {
            // This accepted request owns the same 12-byte construction credit
            // (native 8766A0), disarmed before the loading loop starts.
            GameplayActivityRequests::Fade();
            while (world::TrackLoadingInProgress(streamer)) game::UpdateLoadingFrame();
        }
    }
    if (::nfs::sim::SimulationWorld::UserMode() == 1u) {
        PlaceOnLanes();
        return;
    }
    void* player = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        void** const players = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        player = *reinterpret_cast<void* volatile*>(players);
    }
    // Native does not add a null guard for the absent first player.
    void* const simable = Slot<GetObject>(player, 4)(player);
    void* const placement = FindPlacementInterface(simable);
    if (placement != nullptr) Slot<Place>(placement, 0x68)(placement, position, direction);
}

void ScriptTriggerPlacement::PlaceOnLanes() {
    LanePlacement placement;
    auto* const parameters = Field<race::RaceParameters*>(CurrentRace(), 0x1968);
    parameters->ReadStartPosition(placement.remapped);
    parameters->ReadStartHeading(placement.heading);
    placement.probe.Initialize();
    // Native credit 0 is armed after successful construction, before setup.
    platform::RunWithRuntimeCleanup(PlaceRacers, ReleaseProbe, &placement);
}

void ScriptTriggerPlacement::ReleaseProbe(void* context) {
    static_cast<LanePlacement*>(context)->probe.Destroy();
}

void ScriptTriggerPlacement::AimProbe(LanePlacement& placement) {
    ::nfs::world::WRoadNav::InitializeAtPoint(&placement.probe,
        reinterpret_cast<unsigned>(placement.remapped),
        reinterpret_cast<unsigned>(placement.heading), 0u, 0x3f800000u);
    placement.probe.SnapToSelectableLane();
}

unsigned ScriptTriggerPlacement::CountLanes(LanePlacement& placement, int direction) {
    unsigned count = 0;
    if (world::WRoadNav::StepLane(&placement.probe, direction)) {
        do { ++count; } while (world::WRoadNav::StepLane(&placement.probe, direction));
    }
    return count;
}

void ScriptTriggerPlacement::PlaceRacers(void* context) {
    auto& placement = *static_cast<LanePlacement*>(context);
    placement.probe.navigationMode = 2;
    placement.probe.field_7c = 4;
    placement.probe.laneType = 6;
    placement.backward = 0;
    placement.forward = 0;
    AimProbe(placement);
    placement.backward = CountLanes(placement, -1);
    AimProbe(placement);
    placement.forward = CountLanes(placement, 1);
    placement.odd = ((placement.forward + placement.backward + 1u) & 1u) != 0;
    for (unsigned index = 0; index < 2; ++index) PlaceRacer(placement, index);
}

void ScriptTriggerPlacement::PlaceRacer(LanePlacement& placement, unsigned index) {
    void* const record = race::RecordAt_5dbed0(CurrentRace(), index);
    const bool first = index == 0;
    const unsigned key = static_cast<volatile RacerPlacementRecord*>(record)->key;
    void* const object = FindRacerObject(key);
    void* const carrier = object != nullptr ? FindPlacementInterface(object) : nullptr;
    AimProbe(placement);
    float direction[3];
    math::NormaliseIntoGated(&placement.probe.field_bc, direction);
    if (placement.odd) {
        if (first) {
            if (placement.backward != 0) world::WRoadNav::StepLane(&placement.probe, -1);
        } else {
            world::WRoadNav::StepLane(&placement.probe, 1);
            if (placement.backward == 0) world::WRoadNav::StepLane(&placement.probe, 1);
        }
    } else if (first) {
        if (Signed(placement.backward) > Signed(placement.forward))
            world::WRoadNav::StepLane(&placement.probe, -1);
    } else if (Signed(placement.backward) < Signed(placement.forward)) {
        world::WRoadNav::StepLane(&placement.probe, 1);
    }
    void* const holder = Slot<GetObject>(object, 0x54)(object);
    unsigned standing[3];
    void* const point = Slot<GetPoint>(holder, 0x48)(holder, standing);
    const long double depth = -static_cast<long double>(Field<RawFloat>(point, 8));
    float carried[3];
    // All three raw position words are held before the first arithmetic store.
    const unsigned x = Field<RawWord>(&placement.probe.position[0], 0);
    const unsigned y = Field<RawWord>(&placement.probe.position[1], 0);
    const unsigned z = Field<RawWord>(&placement.probe.position[2], 0);
    carried[0] = __builtin_bit_cast(float, x);
    carried[1] = __builtin_bit_cast(float, y);
    carried[2] = __builtin_bit_cast(float, z);
    carried[0] = static_cast<long double>(direction[0]) * depth + carried[0];
    carried[1] = static_cast<long double>(direction[1]) * depth + carried[1];
    carried[2] = static_cast<long double>(direction[2]) * depth + carried[2];
    Slot<Place>(carrier, 0x68)(carrier, carried, direction);
    race::StoreTwoTriples_5dc750(record, carried, direction);
}
} // namespace nfs::lua
