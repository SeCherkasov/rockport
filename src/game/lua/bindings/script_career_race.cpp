#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/world/legacy/rain.h"
#include "game/sim/world.h"
#include "game/lua/bindings/script_career_race.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/race/database/race_database.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/activities/gameplay_activity.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/lua/original_data/objects.h"

#include <cstddef>

namespace nfs::frontend {
bool NFS_THISCALL TestOrClaim_5dca70(void*, unsigned, unsigned);
void* NFS_THISCALL AwardRivalCar_5a41e0(void*, unsigned);
}
namespace nfs::message {
void* NFS_THISCALL InitId_604740(void* storage, unsigned payload);
void* NFS_THISCALL Post_654af0(void* message, unsigned kind);
}
namespace nfs::world { void StoreScalar_7696b0(float); }

namespace nfs::lua {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct __attribute__((may_alias)) CareerRecord {
    unsigned char unk_00[0xa8];
    unsigned volatile awardedVehicle;
    unsigned volatile flags;
    unsigned char unk_b0[0x364];
    unsigned char garage[1];
};
struct __attribute__((may_alias)) CareerDatabase {
    unsigned unk_00[4];
    CareerRecord* volatile firstProfile;
    unsigned char unk_14[0x118];
    volatile unsigned sessionFlags;
};
struct Player;
using ProfileIndex = int NFS_THISCALL(Player*);
struct PlayerTable { unsigned unk_00[7]; ProfileIndex* volatile profileIndex; };
struct __attribute__((may_alias)) Player { PlayerTable* volatile table; };
struct __attribute__((may_alias)) PlayerSlots {
    unsigned char unk_00[0x34];
    Player* volatile* volatile first;
    unsigned unk_38;
    unsigned volatile count;
};
static_assert(offsetof(CareerRecord, awardedVehicle) == 0xa8);
static_assert(offsetof(CareerRecord, flags) == 0xac);
static_assert(offsetof(CareerRecord, garage) == 0x414);
static_assert(offsetof(CareerDatabase, firstProfile) == 0x10);
static_assert(offsetof(CareerDatabase, sessionFlags) == 0x12c);
static_assert(offsetof(PlayerTable, profileIndex) == 0x1c);
static_assert(offsetof(PlayerSlots, first) == 0x34);
static_assert(offsetof(PlayerSlots, count) == 0x3c);

race::RaceDatabase* CurrentRaces() {
    return Global<race::RaceDatabase* volatile>(::nfs::race::PublishedRaceDatabase::Address());
}
CareerDatabase* CurrentCareer() {
    return Global<CareerDatabase* volatile>(NFS_AT(bss_0091CF90));
}
const race::RaceParameters* FindRace(void* activity) {
    return static_cast<const race::RaceParameters*>(CurrentRaces()->FindForActivity(
        static_cast<const race::GameplayActivity*>(activity)));
}
bool CheckScore(void* activity, unsigned flag) {
    if (activity == nullptr) return false;
    const auto* const race = FindRace(activity);
    if (race == nullptr) return false;
    auto* const database = CurrentRaces();
    const unsigned event = race->EventHash();
    return frontend::TestOrClaim_5dca70(database, event, flag);
}
float ReadTimeOfDay(const race::RaceParameters* race) {
    return race->Read<float>(0x9dff3c3du);
}
} // namespace

void ScriptCareerRace::NotifyChallengeCompleted() {
    // Keep the native twenty-byte carrier; construction remains in its provider.
    struct ChallengeNotice { unsigned words[5]; } notice;
    static_assert(sizeof(ChallengeNotice) == 0x14);
    void* const initialized = message::InitId_604740(&notice, NFS_AT(sharedZeroSentinel));
    message::Post_654af0(initialized, 0x20d60dbfu);
}

void ScriptCareerRace::MarkRapSheet() {
    CareerRecord* const profile = CurrentCareer()->firstProfile;
    profile->flags = profile->flags | 0x10u;
}

unsigned ScriptCareerRace::SetChanceOfRain(float value) {
    // Keep the native unordered policy: NaN takes the upper clamp and stores zero.
    float clamped;
    if (!(value < 1.0f)) clamped = 1.0f;
    else if (value >= 0.0f) clamped = value;
    else clamped = 0.0f;
    const unsigned bits = clamped < 0.01f ? 0xbf800000u : 0u;
    return world::Rain::SetIntensityOverrideBits(bits);
}

void* ScriptCareerRace::EngagedRaceRecord(void* activity) {
    auto* const attributes = &static_cast<race::GameplayObject*>(activity)->attributes;
    void* const value = attrib::GetValuePtr(attributes, 0x9f743a0eu, 0);
    // The native tail reuses its argument word for twelve. The accepted
    // default provider ignores the size and does not borrow that word.
    return value != nullptr ? value : attrib::DefaultValuePtr(12);
}

race::RaceParameters* ScriptCareerRace::FindActivityParameters(void* activity) {
    if (activity == nullptr) return nullptr;
    return CurrentRaces()->FindForActivity(static_cast<const race::GameplayActivity*>(activity));
}

unsigned ScriptCareerRace::SetRoamingActivity(void* activity) {
    if (activity == nullptr) return 0;
    auto* const destination = Global<race::RaceStatus* volatile>(::nfs::race::PublishedRaceStatus::Address());
    const unsigned key = attrib::HandleGetCollectionKey(
        &static_cast<race::GameplayObject*>(activity)->attributes);
    // The destination is the one captured before the collection-key query.
    static_cast<volatile race::RaceStatus*>(destination)->pendingActivity = key;
    return key;
}

unsigned ScriptCareerRace::CountChallengesPassed(unsigned binNumber) {
    race::RaceBin* const bin = CurrentRaces()->FindBin(binNumber);
    return bin == nullptr ? 0u : static_cast<volatile race::RaceBin*>(bin)->matched;
}

unsigned ScriptCareerRace::CountRacesWon(unsigned binNumber) {
    race::RaceBin* const bin = CurrentRaces()->FindBin(binNumber);
    return bin == nullptr ? 0u : static_cast<volatile race::RaceBin*>(bin)->enabled;
}

bool ScriptCareerRace::IsOnlineGame() {
    return (CurrentCareer()->sessionFlags & (1u << 3)) != 0;
}

bool ScriptCareerRace::IsLANGame() {
    return (CurrentCareer()->sessionFlags & (1u << 6)) != 0;
}

bool ScriptCareerRace::IsCareerMode() {
    auto* const status = Global<race::RaceStatus* volatile>(::nfs::race::PublishedRaceStatus::Address());
    return status != nullptr && static_cast<volatile race::RaceStatus*>(status)->mode == 2;
}

unsigned ScriptCareerRace::IsSplitScreen() {
    // Both native aliases return a full zero/one word from the same query.
    return ::nfs::sim::SimulationWorld::UserMode() == 1u;
}

bool ScriptCareerRace::IsUnlocked(void* activity) { return CheckScore(activity, 8); }
bool ScriptCareerRace::IsCompleted(void* activity) { return CheckScore(activity, 2); }

bool ScriptCareerRace::ApplyTimeOfDay(void* activity) {
    const auto* const race = FindRace(activity);
    if (race == nullptr) return false;
    // Each attribute read is independent; an unordered first read continues,
    // while an unordered second read stops. Only the third value is stored.
    const long double first = ReadTimeOfDay(race);
    if (first < Global<volatile float>(NFS_AT(sharedFloatZero))) return false;
    const long double second = ReadTimeOfDay(race);
    if (!(second >= Global<volatile float>(NFS_AT(sharedFloatZero)))) return false;
    volatile float selected = ReadTimeOfDay(race);
    world::StoreScalar_7696b0(selected);
    return false;
}

bool ScriptCareerRace::PrepareSpecialRace(void* activity) {
    if (activity == nullptr) return false;
    const auto* const race = FindRace(activity);
    if (race == nullptr || race->Read<unsigned char>(0x4393f69bu) == 0) return false;
    CareerRecord* const record = CurrentCareer()->firstProfile;
    if ((record->flags & (1u << 20)) != 0) return false;
    void* const awarded = frontend::AwardRivalCar_5a41e0(record->garage, 0x03a94520u);
    // Award can replace the active profile. Capture that destination before
    // reading the reply, as at native605879..605884.
    CareerRecord* const destination = CurrentCareer()->firstProfile;
    const unsigned value = *static_cast<volatile unsigned*>(awarded);
    destination->awardedVehicle = value;
    return true;
}

unsigned char ScriptCareerRace::SkipCareerIntro() {
    if (Global<volatile unsigned>(NFS_AT(bss_00926064)) != 0 ||
        Global<volatile unsigned char>(NFS_AT(bss_00926125)) == 1) return 1;
    auto& players = Global<PlayerSlots>(::nfs::sim::RegisteredInterfaceIndices::Address());
    if (players.count == 0) return 1;
    Player* const player = *players.first;
    if (player == nullptr) return 1;
    const int index = player->table->profileIndex(player);
    auto* const database = CurrentCareer();
    // The native scaled address wraps at 32 bits, including negative indices.
    const unsigned slot = reinterpret_cast<unsigned>(database) + 0x10u +
                          static_cast<unsigned>(index) * 4u;
    CareerRecord* const profile = Global<CareerRecord* volatile>(slot);
    return static_cast<unsigned char>((profile->flags >> 5) & 1u);
}
} // namespace nfs::lua
