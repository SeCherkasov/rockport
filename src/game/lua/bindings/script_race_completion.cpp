namespace nfs::race { struct RacerInfo; }
namespace nfs::replay { void BenchAiNaturalFinish(race::RacerInfo* racer); }
#include "game/net/sessions/online_manager_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/event_record_storage.h"
#include "game/sim/world.h"
#include "game/lua/bindings/script_race_completion.h"
#include "game/race/status/race_status.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/message/events/arena.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::attrib {
int Game_GetRacerIndex(unsigned);
void* NFS_THISCALL GetAt_50104d90(void*, int);
void* NFS_THISCALL ConstructKeyedRecord_62aa90(void*, unsigned);
void NFS_THISCALL RefreshRaceRow_602320(void*, unsigned char);
}
namespace nfs::race { void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned); }
namespace nfs::ai { void NFS_THISCALL Construct_409e60(void*); }
namespace nfs::frontend {
bool NFS_THISCALL TestOrClaim_5dca70(void*, unsigned, unsigned);
void Sweep_580990(int);
template<unsigned Target> void SweepSlots(int);
}
namespace nfs::net {
unsigned char NFS_THISCALL OnlineManager_FinishDriver(void*, int, int, int, int);
}
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::lua {
namespace {
struct Driver;
struct Activity;
using QueryDriver = Driver* NFS_THISCALL(void*);
using QueryActivity = Activity* NFS_THISCALL(Driver*);
using DriverFlag = unsigned char NFS_THISCALL(Driver*);
struct DriverTable {
    unsigned unk00[8];
    QueryActivity* volatile activity;
    DriverFlag* volatile human;
};
struct __attribute__((may_alias)) Driver {
    DriverTable* volatile table;
    void* volatile interfaces;
};
using ActivityFlag = unsigned char NFS_THISCALL(Activity*);
using ActivitySlot = unsigned NFS_THISCALL(Activity*);
struct ActivityTable {
    unsigned unk00[2];
    ActivityFlag* volatile active;
    unsigned unk0c[4];
    ActivitySlot* volatile playerSlot;
};
struct __attribute__((may_alias)) Activity { ActivityTable* volatile table; };
struct Player;
struct PlayerTable { unsigned unk00; QueryDriver* volatile driver; };
struct __attribute__((may_alias)) Player { PlayerTable* volatile table; };
struct __attribute__((may_alias)) LocalPlayers {
    unsigned unk00[13];
    Player* volatile* volatile first;
    unsigned unk38;
    volatile unsigned count;
};
struct __attribute__((may_alias)) CareerProgress {
    unsigned char unk00[0xac];
    volatile unsigned musicFlags;
    unsigned unkB0;
    volatile unsigned cash;
};
struct __attribute__((may_alias)) Profiles {
    unsigned unk00[4];
    CareerProgress* volatile progress[2];
};
struct Interface;
using QueryNotification = void* NFS_THISCALL(Interface*);
struct InterfaceTable { unsigned unk00[25]; QueryNotification* volatile notification; };
struct __attribute__((may_alias)) Interface { InterfaceTable* volatile table; };
static_assert(offsetof(DriverTable, activity) == 0x20);
static_assert(offsetof(DriverTable, human) == 0x24);
static_assert(offsetof(Driver, interfaces) == 4);
static_assert(offsetof(ActivityTable, active) == 8);
static_assert(offsetof(ActivityTable, playerSlot) == 0x1c);
static_assert(offsetof(PlayerTable, driver) == 4);
static_assert(offsetof(LocalPlayers, first) == 0x34);
static_assert(offsetof(LocalPlayers, count) == 0x3c);
static_assert(offsetof(CareerProgress, musicFlags) == 0xac);
static_assert(offsetof(CareerProgress, cash) == 0xb4);
static_assert(offsetof(Profiles, progress) == 0x10);
static_assert(offsetof(InterfaceTable, notification) == 0x64);

race::RaceStatus* CurrentRace() {
    return *reinterpret_cast<race::RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
race::RaceDatabase* CurrentDatabase() {
    return *reinterpret_cast<race::RaceDatabase* volatile*>(::nfs::race::PublishedRaceDatabase::Address());
}
Profiles* CurrentProfiles() {
    return *reinterpret_cast<Profiles* volatile*>(NFS_AT(bss_0091CF90));
}
const race::RaceParameters* Parameters(race::RaceStatus* status) {
    return static_cast<const race::RaceParameters*>(
        static_cast<volatile race::RaceStatus*>(status)->parameters);
}
int Mode(race::RaceStatus* status) {
    return static_cast<volatile race::RaceStatus*>(status)->mode;
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
void SetMusicFlag(unsigned bit) {
    CareerProgress* const progress = CurrentProfiles()->progress[0];
    const unsigned previous = progress->musicFlags;
    progress->musicFlags = previous | bit;
}
Driver* ResolveDriver(volatile unsigned& actualDriver) {
    Driver* driver = reinterpret_cast<Driver*>(actualDriver);
    if (driver != nullptr) return driver;
    auto* const players = reinterpret_cast<LocalPlayers*>(::nfs::sim::RegisteredInterfaceIndices::Address());
    if (players->count == 0) return nullptr;
    Player* const player = *players->first;
    if (player != nullptr) {
        driver = player->table->driver(player);
        actualDriver = reinterpret_cast<unsigned>(driver);
    }
    return driver;
}

void PostPlacement(unsigned index, race::RacerInfo* racer) {
    if (Mode(CurrentRace()) != 1) return;
    const unsigned char secondary = *reinterpret_cast<volatile unsigned char*>(
        NFS_AT(onlineManagerStorage) + 0x110);
    const int position = static_cast<volatile race::RacerInfo*>(racer)->position;
    net::OnlineManager_FinishDriver(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)),
        Signed(index), position, 0, secondary != 0 ? 11 : 1);
}

void UnlockLinkedRaces(attrib::CollectionHandle* collection) {
    unsigned index = 0;
    if (attrib::ValueCount<0xfc8995c8u>(collection) == 0) return;
    do {
        auto* value = static_cast<const volatile unsigned*>(
            attrib::GetValuePtr(collection, 0xfc8995c8u, index));
        if (value == nullptr)
            value = static_cast<const volatile unsigned*>(attrib::DefaultValuePtr(4));
        const unsigned key = *value;
        if (key != 0) {
            const race::RaceParameters* const parameters =
                CurrentDatabase()->FindByCollectionKey(key);
            if (parameters != nullptr) {
                race::RaceDatabase* const database = CurrentDatabase();
                const unsigned identity = parameters->EventHash();
                auto* const score = static_cast<volatile race::RaceScore*>(
                    database->FindOrClaimScore(identity));
                score->flags = score->flags | 4u;
                if (parameters->ReadFlag(0xa4e6fcfdu, 14) == 0)
                    score->flags = score->flags | 8u;
            }
        }
        ++index;
    } while (index < attrib::ValueCount<0xfc8995c8u>(collection));
}

void ResetDriverNotification(Driver* driver) {
    auto* const interface = static_cast<Interface*>(
        stl::SortedFindValue8(driver->interfaces, CodeAddress(0x00403700u)));
    if (interface != nullptr) {
        void* const target = interface->table->notification(interface);
        if (target != nullptr) ai::Construct_409e60(target);
    }
    CurrentRace()->AdjustPostRaceRating(4, driver);
}
void AwardMusicProgress() {
    race::RaceStatus* const status = CurrentRace();
    if (status == nullptr) return;
    const race::RaceParameters* const parameters = Parameters(status);
    if (parameters != nullptr && parameters->ReadFlag(0x2b1f54f6u, 7) != 0 &&
        str::CompareNoCase(parameters->EventID(),
            reinterpret_cast<const char*>(NFS_AT(rdata_008A42EC))) == 0)
        SetMusicFlag(0x8000u);
}
bool ClaimOpenRaces(volatile unsigned& scratch) {
    // Native611D6A replaces the incoming driver word with the held bin.
    auto* collection = reinterpret_cast<attrib::CollectionHandle*>(
        CurrentDatabase()->FindBin(0x13));
    scratch = reinterpret_cast<unsigned>(collection);
    unsigned index = 0;
    if (attrib::ValueCount<0xa7ef40efu>(collection) == 0) return true;
    do {
        const unsigned entry = reinterpret_cast<race::RaceBin*>(collection)
            ->EventHash(0xa7ef40efu, index);
        const race::RaceParameters* const parameters = CurrentDatabase()->FindByEventHash(entry);
        if (parameters != nullptr) {
            const bool named = str::Compare(parameters->EventID(),
                reinterpret_cast<const char*>(NFS_AT(rdata_008A0498))) == 0;
            if (parameters->IsCollectorsEdition() == 0 && !named &&
                !frontend::TestOrClaim_5dca70(CurrentDatabase(), entry, 1)) return false;
            // Only the non-null object path reloads the reused physical word.
            collection = reinterpret_cast<attrib::CollectionHandle*>(scratch);
        }
        ++index;
    } while (index < attrib::ValueCount<0xa7ef40efu>(collection));
    return true;
}
} // namespace

struct ScriptRaceCompletion::PendingEvent {
    Activity* source;
    attrib::CollectionHandle* collection;
    unsigned index;
    void* allocation;
    bool armed;
};
void ScriptRaceCompletion::ConstructEvent(void* payload) {
    auto& event = *static_cast<PendingEvent*>(payload);
    Activity* const source = event.source;
    attrib::CollectionHandle* const collection = event.collection;
    const unsigned index = event.index;
    void* const allocation = message::EventArena::Allocate(12);
    event.allocation = allocation;
    event.armed = true;
    if (allocation != nullptr) {
        if (source != nullptr) ::nfs::message::EventRecordStorage::InitializeOne(
            allocation,
            NFS_AT_INT(rdata_008A7500, __builtin_offsetof(::nfs::copy::Rdata_008A7500, field_14)),
            source);
        else {
            const unsigned value = *static_cast<const volatile unsigned*>(
                attrib::GetAt_50104d90(collection, Signed(index)));
            attrib::ConstructKeyedRecord_62aa90(allocation, value);
        }
    }
    event.armed = false;
}
void ScriptRaceCompletion::CancelEvent(void* payload) {
    auto& event = *static_cast<PendingEvent*>(payload);
    if (!event.armed) return;
    event.armed = false;
    message::EventArena::Account(event.allocation);
}
void ScriptRaceCompletion::PostSourceEvent(void* source) {
    PendingEvent event{static_cast<Activity*>(source), nullptr, 0, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructEvent, CancelEvent, &event);
}
void ScriptRaceCompletion::PostCollectionEvent(void* collection, unsigned index) {
    PendingEvent event{nullptr, static_cast<attrib::CollectionHandle*>(collection), index, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructEvent, CancelEvent, &event);
}

void ScriptRaceCompletion::NotifyFinishedIncoming(volatile unsigned* arguments) {
    Driver* driver = ResolveDriver(arguments[0]);
    const unsigned index = static_cast<unsigned>(
        attrib::Game_GetRacerIndex(reinterpret_cast<unsigned>(driver))) - 1u;
    auto* const racer = static_cast<race::RacerInfo*>(
        race::RecordAt_5dbed0(CurrentRace(), index));
    racer->FinishRace();
    static_cast<volatile race::RacerInfo*>(racer)->distancePercent = 100.0f;
    CurrentRace()->SortStandings();

    if (driver->table->human(driver) != 0) {
        if (::nfs::sim::SimulationWorld::UserMode() == 1 &&
            static_cast<volatile race::RacerInfo*>(racer)->driver == nullptr &&
            static_cast<volatile race::RacerInfo*>(racer)->stopFlags[2] == 0 &&
            static_cast<volatile race::RacerInfo*>(racer)->stopFlags[1] == 0) {
            Activity* const source = driver->table->activity(driver);
            if (source != nullptr && source->table->active(source) != 0)
                PostSourceEvent(source);
            driver = reinterpret_cast<Driver*>(arguments[0]);
        }
        PostPlacement(index, racer);
        bool finish = true;
        if (static_cast<volatile race::RacerInfo*>(racer)->position == 1) {
            Activity* const source = driver->table->activity(driver);
            const unsigned slot = source->table->playerSlot(source);
            if (slot <= 1) {
                const race::RaceParameters* const parameters = Parameters(CurrentRace());
                auto* const collection = static_cast<const volatile race::RaceParameters*>(parameters)->attributes;
                auto* const status = static_cast<volatile race::RaceStatus*>(CurrentRace());
                if (status->hasBeenWon == 0) {
                    status->hasBeenWon = 1;
                    race::RaceDatabase* const database = CurrentDatabase();
                    const unsigned identity = parameters->EventHash();
                    const bool claimed = frontend::TestOrClaim_5dca70(database, identity, 2);
                    race::RaceStatus* const current = CurrentRace();
                    if (Mode(current) == 2) {
                        CareerProgress* const progress = CurrentProfiles()->progress[slot];
                        const int cash = math::IntegerConversion::ToInt32(Parameters(current)->CashValue());
                        const unsigned previous = progress->cash;
                        progress->cash = previous + static_cast<unsigned>(cash);
                        if (!claimed) {
                            unsigned item = 0;
                            if (attrib::ValueCount<0x50104d90u>(collection) != 0) {
                                do { PostCollectionEvent(collection, item); ++item; }
                                while (item < attrib::ValueCount<0x50104d90u>(collection));
                            }
                        }
                        frontend::SweepSlots<0x00581f70u>(Signed(slot));
                        frontend::Sweep_580990(Signed(slot));
                    }
                    if (!claimed) UnlockLinkedRaces(collection);
                    driver = reinterpret_cast<Driver*>(arguments[0]);
                }
                attrib::RefreshRaceRow_602320(CurrentDatabase(), 1);
                attrib::GameplayManager::RefreshEngageTriggerIcons();
            }
            finish = ::nfs::sim::SimulationWorld::UserMode() == 1;
        }
        if (finish) racer->ForceStop();
    }
    ResetDriverNotification(driver);
    AwardMusicProgress();
    if (ClaimOpenRaces(arguments[0])) SetMusicFlag(0x10000u);
    ::nfs::replay::BenchAiNaturalFinish(racer);
}
} // namespace nfs::lua
