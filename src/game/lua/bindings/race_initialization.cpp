#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/object_index_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/event_record_storage.h"
#include "game/sim/world.h"
#include "game/lua/bindings/race_vehicle_candidates.h"
#include "game/lua/bindings/object_extents.h"
#include "game/lua/bindings/race_initialization.h"
#include "game/lua/bindings/race_participant_commands.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_network.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/audio/effects/audio_system.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/fast_memory.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL CreateVehicle_5e8e60(void*, unsigned);
}
namespace nfs::math {
void NFS_THISCALL PublishClampedStickAxis(void*);
void TurnRowsAboutSecondAxis(const void*, float, void*);
void CrossIntoFirst(float*, const float*, const float*);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
void NFS_THISCALL ElementFree_613790(void*);
}
namespace nfs::lua {

namespace {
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
race::RaceStatus* CurrentRace() {
    return Global<race::RaceStatus*>(::nfs::race::PublishedRaceStatus::Address());
}
race::RaceParameters* Parameters() {
    return static_cast<race::RaceParameters*>(Field<void*>(CurrentRace(), 0x1968));
}
int RacerCount() { return Field<int>(CurrentRace(), 0x1958); }
void** Players() {
    return Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)));
}
unsigned PlayerCount() { return Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u))); }
void** ListEnd(void** base, unsigned count) {
    return reinterpret_cast<void**>(reinterpret_cast<unsigned>(base) + count * 4u);
}
void** ActivityObjects() {
    return Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
}
unsigned ActivityObjectCount() { return Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)); }
using SetFlag = void NFS_THISCALL(void*, int);
using SetPlacement = unsigned char NFS_THISCALL(void*, const float*, const float*);
using SetRacer = void NFS_THISCALL(void*, void*);

const void* Attribute(void* handle, unsigned key, unsigned bytes) {
    const void* answer = attrib::GetValuePtr(handle, key, 0);
    if (answer == nullptr) answer = attrib::DefaultValuePtr(bytes);
    return answer;
}
long double Wide(float value) { return value; }
float NegativeScale() {
    return *reinterpret_cast<const float*>(NFS_AT(earlySharedFloatNegativeOne));
}
void RemapCollectionPoint(float* point, const float* axes) {
    // All three source loads precede the first store, including when aliased.
    // Native FLD/FCHS/FSTP also preserves the F32 quieting/rounding boundary.
    asm volatile("flds 0(%[axes])\n\tflds 8(%[axes])\n\tflds 4(%[axes])\n\t"
        "fchs\n\tfstps 0(%[point])\n\tfstps 4(%[point])\n\tfstps 8(%[point])"
        : : [axes] "r"(axes), [point] "r"(point)
        : "memory", "st", "st(1)", "st(2)");
}
} // namespace

struct RaceInitialization::Session {
    volatile unsigned* original;
    world::WRoadNav probe;
    containers::NodeList vehicles;
    containers::RingLinks* selectedHead;
    containers::RingValueNode* nextVehicle;
    attrib::CollectionHandle location;
    volatile float marginOrSide;
    float heading[3];
    float point[3];
    float forward[3];
    void* event;
    volatile bool probeArmed;
    volatile bool vehiclesArmed;
    volatile bool locationArmed;
    volatile bool eventArmed;
};

void RaceInitialization::InitializeIncoming(volatile unsigned* original) {
    Session session;
    session.original = original;
    session.probeArmed = false;
    session.vehiclesArmed = false;
    session.locationArmed = false;
    session.eventArmed = false;
    platform::RunWithRuntimeCleanup(Run, Unwind, &session);
}

void RaceInitialization::ResetRace() {
    CurrentRace()->ClearRacers();
    math::PublishClampedStickAxis(CurrentRace());
    attrib::GameplayManager::Current()->ClearStockCars();
    world::RoadNetwork::ResetShortcuts();
    void* const first = Global<void*>(NFS_AT(bss_0092C67C));
    if (first != nullptr) Slot<SetFlag>(first, 8)(first, 1);
    void* const second = Global<void*>(NFS_AT(bss_0092C674));
    if (second != nullptr) Slot<SetFlag>(second, 4)(second, 1);
    void** player = Players();
    void** const end = ListEnd(player, PlayerCount());
    for (; player != end; ++player) RaceParticipantCommands::AddPlayer(*player);
}

void RaceInitialization::AddOpponents(Session& session) {
    race::RaceParameters* const parameters = Parameters();
    session.marginOrSide = 0.0f;
    if (::nfs::sim::SimulationWorld::UserMode() != 0 || parameters->RaceType() == 4) return;
    const unsigned racers = static_cast<unsigned>(RacerCount());
    const unsigned missing = 1u - racers + parameters->Count<0x5839fa1au>();
    for (unsigned index = 0; index < missing; ++index) {
        auto* const opponent = static_cast<unsigned char*>(
            parameters->OpponentCharacter(__builtin_bit_cast(int, index)));
        CurrentRace()->AddRacer(opponent);
        if (Field<int>(CurrentRace(), 0x1964) != 2) continue;
        const auto* const value = static_cast<const float*>(
            Attribute(opponent + 4, 0xb1ece070u, 4));
        const float current = *value;
        session.marginOrSide = current > session.marginOrSide ? current : session.marginOrSide;
    }
}

void RaceInitialization::InitializeProbe(Session& session) {
    // This is the first read of the original incoming object, after callbacks.
    void* const object = reinterpret_cast<void*>(*session.original);
    const float x = Field<float>(object, 0x34);
    const float y = Field<float>(object, 0x38);
    const unsigned z = Field<unsigned>(object, 0x3c);
    session.heading[0] = static_cast<float>(Wide(x) * NegativeScale());
    session.heading[1] = static_cast<float>(Wide(y) * NegativeScale());
    session.heading[2] = static_cast<float>(Wide(__builtin_bit_cast(float, z)) * NegativeScale());
    void* const point = static_cast<unsigned char*>(object) + 0x28;
    session.probe.Initialize();
    session.probeArmed = true;
    session.probe.navigationMode = 2;
    world::WRoadNav::InitializeAtPoint(&session.probe, reinterpret_cast<unsigned>(point),
        reinterpret_cast<unsigned>(session.heading), 0, 0x3f800000u);
}

void RaceInitialization::SelectVehicles(Session& session) {
    Field<unsigned char>(CurrentRace(), 0x4548) = 1;
    const float margin = session.marginOrSide;
    session.vehicles.unknown_00 = reinterpret_cast<void*>(__builtin_bit_cast(unsigned, margin));
    float extents[3];
    void** const first = Players();
    ObjectExtents::Grow(reinterpret_cast<ObjectExtentPoint*>(extents), first,
        ListEnd(first, PlayerCount()), __builtin_bit_cast(unsigned, margin),
        __builtin_bit_cast(unsigned, margin), __builtin_bit_cast(unsigned, margin));
    session.vehicles.head = static_cast<containers::RingLinks*>(
        containers::NodeList::CreateSentinel(12));
    session.vehicles.size = 0;
    session.vehiclesArmed = true;
    RaceVehicleCandidates::Select(&session.vehicles, 3,
        reinterpret_cast<const unsigned*>(extents));
    session.selectedHead = session.vehicles.head;
    session.nextVehicle = static_cast<containers::RingValueNode*>(session.selectedHead->next);
}

void RaceInitialization::PlaceFromCollection(Session& session, unsigned collection) {
    session.location.BindByKey(0x5cea9d46u, collection, 8, 0, nullptr);
    session.locationArmed = true;
    const auto* const axes = static_cast<const float*>(
        Attribute(&session.location, 0x9f743a0eu, 12));
    float matrix[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    volatile float along[3] = {0, 0, 1};
    const auto* const degrees = static_cast<const float*>(
        Attribute(&session.location, 0x5a6a57c6u, 4));
    volatile float turns = static_cast<float>(Wide(*degrees) *
        *reinterpret_cast<const float*>(NFS_AT(rdata_008A3874)));
    math::TurnRowsAboutSecondAxis(matrix, turns, matrix);
    // Native state 2 still owns the handle while the first two products sum.
    // An extended spill preserves that value without adding an F32 boundary.
    volatile long double firstPair = Wide(matrix[4]) * along[1] + Wide(matrix[8]) * along[2];
    session.locationArmed = false;
    volatile float turned[3];
    turned[0] = static_cast<float>(firstPair + Wide(matrix[0]) * along[0]);
    turned[1] = static_cast<float>((Wide(matrix[1]) * along[0] +
        Wide(matrix[9]) * along[2]) + Wide(matrix[5]) * along[1]);
    turned[2] = static_cast<float>((Wide(matrix[2]) * along[0] +
        Wide(matrix[6]) * along[1]) + Wide(matrix[10]) * along[2]);
    RemapCollectionPoint(session.point, axes);
    session.forward[0] = turned[0];
    session.forward[1] = turned[1];
    session.forward[2] = turned[2];
    session.location.Release();
    // The named-placement path reloads EDI from the list after Release.
    session.selectedHead = session.vehicles.head;
}

void RaceInitialization::PlaceAlongRoad(Session& session) {
    session.probe.Advance(0x40e00000u, session.heading, 0);
    volatile float direction[3];
    direction[0] = static_cast<float>(Wide(session.probe.field_bc) * NegativeScale());
    const unsigned baseBits[3] = {
        Field<unsigned>(&session.probe, 0x98), Field<unsigned>(&session.probe, 0x9c),
        Field<unsigned>(&session.probe, 0xa0)};
    direction[1] = static_cast<float>(Wide(session.probe.field_c0) * NegativeScale());
    direction[2] = static_cast<float>(Wide(session.probe.field_c4) * NegativeScale());
    float up[3] = {0, 1, 0};
    float across[3];
    math::CrossIntoFirst(across, up, const_cast<const float*>(direction));
    volatile float scaled[3];
    scaled[0] = static_cast<float>(Wide(across[0]) * session.marginOrSide);
    scaled[1] = static_cast<float>(Wide(across[1]) * session.marginOrSide);
    scaled[2] = static_cast<float>(Wide(across[2]) * session.marginOrSide);
    volatile float moved[3];
    moved[0] = static_cast<float>(Wide(__builtin_bit_cast(float, baseBits[0])) + scaled[0]);
    moved[1] = static_cast<float>(Wide(__builtin_bit_cast(float, baseBits[1])) + scaled[1]);
    moved[2] = static_cast<float>(Wide(__builtin_bit_cast(float, baseBits[2])) + scaled[2]);
    session.point[0] = moved[0]; session.point[1] = moved[1]; session.point[2] = moved[2];
    session.forward[0] = direction[0]; session.forward[1] = direction[1];
    session.forward[2] = direction[2];
}

void RaceInitialization::CreateVehicle(Session& session, void* racer) {
    unsigned key = 0;
    if (session.vehicles.size != 0) {
        if (reinterpret_cast<containers::RingLinks*>(session.nextVehicle) == session.selectedHead) {
            session.nextVehicle = static_cast<containers::RingValueNode*>(session.selectedHead->next);
        }
        key = session.nextVehicle->value;
        session.nextVehicle = static_cast<containers::RingValueNode*>(session.nextVehicle->links.next);
    }
    void* const vehicle = attrib::CreateVehicle_5e8e60(racer, key);
    if (vehicle == nullptr) return;
    Slot<SetPlacement>(vehicle, 0x68)(vehicle, session.point, session.forward);
    void* const face = stl::SortedFindValue8(Field<void*>(vehicle, 4), CodeAddress(0x004037e0u));
    if (face != nullptr) Slot<SetRacer>(face, 0x4c)(face, racer);
}

void RaceInitialization::PlaceRacers(Session& session) {
    session.marginOrSide = 1.5f;
    for (unsigned index = 0; __builtin_bit_cast(int, index) < RacerCount(); ++index) {
        void* const racer = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(CurrentRace()) + 0x18u + index * 0x194u);
        auto* const owner = Field<unsigned char*>(racer, 4);
        if (owner == nullptr) continue;
        const unsigned collection = *static_cast<const unsigned*>(
            Attribute(owner + 4, 0xfb84be75u, 4));
        if (collection != 0) PlaceFromCollection(session, collection);
        else PlaceAlongRoad(session);
        CreateVehicle(session, racer);
        session.marginOrSide = static_cast<float>(Wide(session.marginOrSide) * NegativeScale());
    }
}

void RaceInitialization::CommitGameplay(Session& session) {
    Field<unsigned char>(CurrentRace(), 0x4548) = 0;
    void* const activity = Parameters()->Activity();
    attrib::GameplayManager::Current()->PreloadStockCars(activity);
    void* const gameplay = Field<void*>(Parameters(), 8);
    const char* const name = *static_cast<const char* const*>(
        Attribute(gameplay, 0xd686d61eu, 4));
    if (name != nullptr && name[0] != 0) {
        attrib::GameplayManager::ReserveStockCar(attrib::GameplayManager::Current(), name);
    }
    if (Field<int>(CurrentRace(), 0x1964) == 2) {
        session.event = message::EventArena::Allocate(8);
        session.eventArmed = true;
        if (session.event != nullptr) ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::CommitAudioAssets>(session.event);
        session.eventArmed = false;
        session.event = message::EventArena::Allocate(8);
        session.eventArmed = true;
        if (session.event != nullptr) ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::CommitRenderAssets>(session.event);
        session.eventArmed = false;
    }
    for (void** entry = ActivityObjects();
         entry != ListEnd(ActivityObjects(), ActivityObjectCount()); ++entry) {
        void* const object = *entry;
        Slot<SetFlag>(object, 0x24)(object, 0);
    }
    audio::AudioSystem::Current()->StartNewGamePlay();
}

void RaceInitialization::ReleaseSelections(Session& session) {
    auto* const head = session.selectedHead;
    auto* node = static_cast<containers::RingLinks*>(head->next);
    head->next = head;
    session.vehiclesArmed = false;
    head->previous = head;
    while (node != head) {
        auto* const next = static_cast<containers::RingLinks*>(node->next);
        memory::FastMem::Global().Free(node, 12, nullptr);
        node = next;
    }
    memory::FastMem::Global().Free(head, 12, nullptr);
}

void RaceInitialization::ReleaseTransient(void* context) {
    auto& session = *static_cast<Session*>(context);
    // Native states 2 and 3/4 are alternatives, each enclosing list state 1.
    if (session.eventArmed) {
        session.eventArmed = false;
        message::EventArena::Account(session.event);
    } else if (session.locationArmed) {
        session.locationArmed = false;
        session.location.Release();
    }
}

void RaceInitialization::ReleaseSelectedVehicles(void* context) {
    auto& session = *static_cast<Session*>(context);
    if (session.vehiclesArmed) {
        session.vehiclesArmed = false;
        stl::ElementFree_613790(&session.vehicles);
    }
}

void RaceInitialization::ReleaseProbe(void* context) {
    auto& session = *static_cast<Session*>(context);
    if (session.probeArmed) {
        session.probeArmed = false;
        session.probe.Destroy();
    }
}

void RaceInitialization::UnwindSelectedVehicles(void* context) {
    platform::RunWithRuntimeCleanup(ReleaseSelectedVehicles, ReleaseProbe, context);
}

void RaceInitialization::Unwind(void* context) {
    // Keep the enclosing credits registered while each inner cleanup runs.
    platform::RunWithRuntimeCleanup(ReleaseTransient, UnwindSelectedVehicles, context);
}

void RaceInitialization::Run(void* context) {
    auto& session = *static_cast<Session*>(context);
    ResetRace();
    AddOpponents(session);
    InitializeProbe(session);
    SelectVehicles(session);
    PlaceRacers(session);
    CommitGameplay(session);
    ReleaseSelections(session);
    session.probeArmed = false;
    session.probe.Destroy();
}
} // namespace nfs::lua
