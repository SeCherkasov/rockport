#include "game/sim/quick_game_computation.h"

#if defined(__i386__)
#include "game/sim/activity_type_names.h"
#include "game/sim/interface_list_storage.h"
#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/sim/cinematic_storage.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/sim/activity_names.h"
#include "game/ai/actions/activity_names.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/sim/object_index_storage.h"
#include "game/world/roads/trackstreamer.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/event_record_storage.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/sim/interface_registry.h"
#include "game/sim/quick_game.h"
#include "game/sim/service_factory_registry.h"
#include "game/sim/creation_registry.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/parameters/custom_race.h"
#include "game/race/status/race_status.h"
#include "game/race/database/race_database.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"
#include "game/sim/original_data/objects.h"

namespace nfs {
unsigned HashString(const char* text);
}
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}
namespace nfs::camera {
bool CanProceed_6ef150();
}
namespace nfs::sim {
namespace {
template<class T> T volatile& Global(unsigned address) {
    return *reinterpret_cast<T volatile*>(address);
}
template<class T> T volatile& At(void* object, unsigned offset) {
    return *reinterpret_cast<T volatile*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class F> F* Slot(void* object, unsigned offset) {
    return At<F*>(At<void*>(object, 0), offset);
}
using HashFn = unsigned(const char*);
using AskFn = unsigned char NFS_THISCALL(void*);
using CountFn = void NFS_THISCALL(void*, unsigned);
using PlainFn = void NFS_THISCALL(void*);

struct __attribute__((may_alias)) PointerIndex {
    unsigned unknown00;
    unsigned volatile storage;
    unsigned unknown08;
    unsigned volatile count;
};
PointerIndex& Vehicles() {
    return *reinterpret_cast<PointerIndex*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::SlotOffset(1u)));
}
PointerIndex& PendingObjects() {
    return *reinterpret_cast<PointerIndex*>(NFS_AT(loadReceiverRegistry));
}
PointerIndex& Players() {
    return *reinterpret_cast<PointerIndex*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerIndexOffset));
}
bool AllVehiclesReady(unsigned key, unsigned slot) {
    auto& list = Vehicles();
    unsigned endBase = list.storage;
    unsigned cursor = endBase;
    unsigned count = list.count;
    while (cursor != endBase + count * 4u) {
        void* const vehicle = Global<void*>(cursor);
        if (vehicle != nullptr) {
            void* const face = static_cast<InterfaceRegistry*>(At<void*>(vehicle, 4))->Find(key);
            if (face != nullptr && Slot<AskFn>(face, slot)(face) == 0) return false;
            endBase = list.storage;
        }
        count = list.count;
        cursor += 4;
    }
    return true;
}
// Established four-word player factory value ABI.
struct FactoryArgs { unsigned words[4]; };
struct __attribute__((may_alias)) Factory {
    unsigned volatile key;
    void* (*volatile create)(FactoryArgs);
    Factory* volatile next;
};
Factory* FindFactory(void* first, unsigned key) {
    auto* factory = static_cast<Factory*>(first);
    while (factory != nullptr) {
        if (factory->key == key) return factory;
        factory = factory->next;
    }
    return nullptr;
}
void* FindIn(void* object, unsigned key) {
    return static_cast<InterfaceRegistry*>(At<void*>(object, 4))->Find(key);
}
void ConfigurePlayer(void* player, unsigned port, unsigned index, unsigned kind) {
    void* const face = FindIn(player, CodeAddress(0x006200d0u));
    if (face == nullptr) return;
    using PortFn = void NFS_THISCALL(void*, int);
    const int assignedPort = At<signed char>(NFS_OBJ(bss_0091CF90, .field_00), port);
    Slot<PortFn>(face, 0x30)(face, assignedPort);
    Slot<CountFn>(face, 0x18)(face, index);
    Slot<CountFn>(face, 0x28)(face, kind);
}

int Truncate(long double value) {
    int low;
    void (*const target)() = ::nfs::math::LoadX87TruncationEntry();
    asm volatile("fldt %1\n\tcall *%2" : "=a"(low) : "m"(value), "r"(target)
        : "edx", "ecx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return low;
}
struct StateEvent {
    void* volatile allocation;
    bool volatile armed;
    ::nfs::message::EventRecordStorage::HeaderInitializer* constructor;
};
void ReleaseStateEvent(void* payload) {
    auto& event = *static_cast<StateEvent*>(payload);
    if (!event.armed) return;
    event.armed = false;
    using Release = void(void*, unsigned);
    CodeAt<Release>(0x00627420u)(event.allocation, 8u);
}
void ConstructStateEvent(void* payload) {
    auto& event = *static_cast<StateEvent*>(payload);
    void* const block = memory::BumpAllocate(8u);
    event.allocation = block;
    event.armed = true;
    if (block != nullptr) {
        event.constructor(block);
    }
    event.armed = false;
}
void MakeStateEvent(::nfs::message::EventRecordStorage::HeaderInitializer* constructor) {
    StateEvent event{nullptr, false, constructor};
    platform::RunWithRuntimeCleanup(ConstructStateEvent, ReleaseStateEvent, &event);
}
void AnnounceActivity(unsigned text) {
    const unsigned key = HashString(reinterpret_cast<const char*>(text));
    CreationRegistry::CreateActivity(key, 0u, 0u, 0u);
}
}  // namespace

bool QuickGame::OwnsTask(void* candidate) const {
    return candidate == task;
}
void QuickGame::ConfigureStartupRace() {
    if (NFS_OBJ(bss_00926064) == 0) return;
    if (::nfs::race::RaceDatabase::ReadStartupRace(static_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())))) return;
    if (NFS_OBJ(bss_00926068, .text[0]) == 0) return;
    auto* const database = reinterpret_cast<race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()));
    const unsigned eventHash = HashString(
        reinterpret_cast<const char*>(NFS_AT(bss_00926068)));
    auto* const source = database->FindByEventHash(eventHash);
    if (source == nullptr) return;
    auto* const custom = reinterpret_cast<race::CustomRace*>(race::RaceDatabase::CreateCustomRace(
        reinterpret_cast<race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), source));
    custom->SetReversed(NFS_OBJ(bss_00926084) == 1u);
    const bool usesLaps = source->ReadFlag(0x6a9a6f5bu, 8u) != 0;
    const unsigned configuredLaps = ::nfs::race::RuntimeLaunchOptions::Current().lapCount;
    race::CustomRace::SetLapCount(custom, usesLaps ? configuredLaps : 1u);
    const unsigned noTraffic = NFS_OBJ(bss_00926094);
    const unsigned traffic = Global<unsigned>(NFS_AT(bss_00926090));
    race::CustomRace::SetTrafficDensity(custom, static_cast<int>(noTraffic != 0 ? 0u : traffic));
    custom->SetOpponentCount(NFS_OBJ(bss_00926080));
    race::CustomRace::SetCatchUpEnabled(custom, ::nfs::race::RuntimeLaunchOptions::Current().catchUp);
    if (::nfs::race::RuntimeLaunchOptions::Current().disableCops != 0) race::CustomRace::SetCopsEnabled(custom, 0);
    const unsigned type = static_cast<unsigned>(custom->params.RaceType());
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x18) = type;
    reinterpret_cast<race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))
        ->SelectCurrentRace(&custom->params, 0);
    race::RaceDatabase::RetireCustomRace(
        reinterpret_cast<race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), custom);
}
void QuickGame::CreatePlayers() {
    const bool two = NFS_OBJ(bss_00988E04) == 1u;
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_008B0614));
    const unsigned hash = ::nfs::Named<HashFn>(&::nfs::HashString)(name);
    void* player = nullptr;
    Factory* const factory = FindFactory(NFS_OBJ(bss_00988EC4), hash);
    if (factory != nullptr) {
        FactoryArgs args;
        args.words[0] = 0u;
        args.words[1] = 0u;
        args.words[2] = 0u;
        args.words[3] = 0u;
        player = factory->create(args);
    }
    ConfigurePlayer(::nfs::Opaque(player), 0xcu, 0u, 1u);
    if (!two) {
        return;
    }
    void* const second = ServiceFactoryRegistry::MakeByKey(
        ::nfs::Named<HashFn>(&::nfs::HashString)(name), 0u, 0u, 0u);
    ConfigurePlayer(second, 0xdu, 1u, 2u);
}

void QuickGame::ResetRace() {
    auto& players = Players();
    if (players.count != 0) {
        void* const first = Global<void*>(players.storage);
        if (first != nullptr && Slot<AskFn>(first, 0x40)(first)) {
            Slot<PlainFn>(first, 0x50)(first);
        }
    }
    gameBreaker = 0;
}

bool QuickGame::IsStateDone() const {
    switch (stage) {
    case 0:
        return !world::TrackLoadingInProgress(
            &::nfs::world::TrackStreamer::Current());
    case 2:
        return AllVehiclesReady(CodeAddress(0x005dbd40u), 4);
    case 3:
        return AllVehiclesReady(CodeAddress(0x00404ff0u), 8);
    case 5: {
        auto& list = PendingObjects();
        unsigned endBase = list.storage;
        unsigned cursor = endBase;
        unsigned count = list.count;
        while (cursor != endBase + count * 4u) {
            void* const object = Global<void*>(cursor);
            if (Slot<AskFn>(object, 0x14)(object) == 0) return false;
            endBase = list.storage;
            count = list.count;
            cursor += 4;
        }
        return true;
    }
    case 6: {
        void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        return race == nullptr || !::nfs::race::RaceStatus::HasUnreadyAudible(
            static_cast<::nfs::race::RaceStatus*>(race));
    }
    case 7: {
        void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        if (race != nullptr && ::nfs::race::RaceStatus::HasUnreadyRenderable(
            static_cast<::nfs::race::RaceStatus*>(race))) return false;
        if (::nfs::race::RaceDatabase::ReadStartupRace(static_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())))) return true;
        if (At<unsigned char>(static_cast<void*>(::nfs::attrib::GameplayManager::Current()), 0x111) == 0) return true;
        using SetNumber = void NFS_THISCALL(void*, int);
        void* screen = NFS_OBJ(copManagerPursuitFace);
        Slot<SetNumber>(screen, 0x2c)(screen, 0);
        // The table is captured before the x87 conversion helper runs.
        void* const state = ::nfs::attrib::GameplayManager::Current();
        screen = NFS_OBJ(copManagerPursuitFace);
        const long double amountValue = At<float>(state, 0x114);
        void* const screenTable = At<void*>(screen, 0);
        const int amount = Truncate(amountValue);
        At<SetNumber*>(screenTable, 0x34)(screen, amount);
        screen = NFS_OBJ(copManagerPursuitFace);
        if (Slot<AskFn>(screen, 0x20)(screen) == 0) return false;
        void* const currentState = ::nfs::attrib::GameplayManager::Current();
        At<unsigned char>(currentState, 0x111) = 0;
        At<unsigned>(currentState, 0x114) = 0;
        return true;
    }
    case 8:
        if (Global<unsigned char>(NFS_AT(data_008F3F38)) != 0) return true;
        ::nfs::frontend::LoadingScreenMayAdvance() = 1;
        return false;
    case 9: {
        void* const monitor = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        return monitor == nullptr || Slot<AskFn>(monitor, 0x38)(monitor) != 0;
    }
    default:
        return true;
    }
}

void QuickGame::BeginState() {
    const unsigned current = stage;
    if (current - 1u > 6u) return;
    switch (current) {
    case 1: {
        ConfigureStartupRace();
        CreatePlayers();
        CreateCars(spawnPosition);
        return;
    }
    case 2:
    case 6:
        MakeStateEvent(&::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::CommitAudioAssets>);
        return;
    case 3:
    case 7:
        MakeStateEvent(&::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::CommitRenderAssets>);
        return;
    case 4:
        AnnounceActivity(NFS_AT(avoidableManagerActivityName));
        AnnounceActivity(NFS_AT(copManagerActivityLabel, offsetof(::nfs::copy::CopManagerActivityLabel, name)));
        AnnounceActivity(::nfs::ai::dispatch::kTrafficManagerFactoryName.Address());
        AnnounceActivity(NFS_AT(rdata_008B06C8));
        AnnounceActivity(NFS_AT(pathFinderActivityName));
        AnnounceActivity(NFS_AT(gameplayActivityName));
        AnnounceActivity(activity_names::Gps.Address());
        AnnounceActivity(activity_names::NisListener.Address());
        return;
    default:
        return;
    }
}
int QuickGame::AdvanceState(int state) {
    const QuickGameStateServices services{
        this,
        +[](void* game) { return static_cast<QuickGame*>(game)->IsStateDone(); },
        +[](void* game) { static_cast<QuickGame*>(game)->BeginState(); },
        +[](void*) { return camera::CanProceed_6ef150(); }};
    return AdvanceQuickGameState(stage, state, services);
}
bool QuickGame::ShouldPauseInput() {
    void* const simulation = NFS_OBJ(bss_009885E0);
    const unsigned volatile* const state = simulation != nullptr
        ? &At<unsigned>(simulation, 0x2c) : nullptr;
    return PauseQuickGameInput(state,
        +[](void*) { return Global<void*>(CinematicDirectorAddress()) != nullptr; }, nullptr);
}
}  // namespace nfs::sim

#endif

namespace nfs::sim {
int AdvanceQuickGameState(unsigned volatile& stage, int state,
                          const QuickGameStateServices& services) {
    if ((state == 0 || state == 1) && static_cast<int>(stage) < 10) {
        if (services.isDone(services.context)) {
            stage = stage + 1u;
            services.begin(services.context);
        }
        return 1;
    }
    return services.canProceed(services.context) ? 3 : 4;
}

bool PauseQuickGameInput(const unsigned volatile* simulationState,
                         bool (*cinematicActive)(void*), void* context) {
    if (simulationState == nullptr || *simulationState != 3u) return true;
    return cinematicActive(context);
}
}  // namespace nfs::sim
