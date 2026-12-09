#include "game/race/status/race_publication.h"
#include "game/init/original_data/objects.h"
#include "game/message/events/event_record_storage.h"
#include "game/lua/bindings/script_racer_progress.h"
#include "game/lua/bindings/race_participant_commands.h"
#include "game/race/racers/racer_info.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { int Game_GetRacerIndex(unsigned); }
namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned);
void NFS_THISCALL StoreGridCell_5dc260(void*, unsigned, unsigned, float);
}
namespace nfs::stl { void* FindPairByKey_5d51f0(const void*, const void*, unsigned); }

namespace nfs::lua {
namespace {
race::RaceStatus* CurrentLapRace() {
    return *reinterpret_cast<race::RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
const race::RaceParameters* Parameters(race::RaceStatus* race) {
    return static_cast<const race::RaceParameters*>(
        static_cast<volatile race::RaceStatus*>(race)->parameters);
}
int Count(race::RaceStatus* race) {
    return static_cast<volatile race::RaceStatus*>(race)->racerCount;
}
race::RacerInfo* RacerAt(race::RaceStatus* race, unsigned index) {
    return static_cast<race::RacerInfo*>(race::RecordAt_5dbed0(race, index));
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

// This table maps raw racer identities to simulation handles; neither is owned.
struct __attribute__((may_alias)) HandlePair {
    unsigned identity;
    volatile unsigned handle;
};
struct __attribute__((may_alias)) HandleDirectory {
    unsigned unk00;
    volatile unsigned first;
    unsigned unk08;
    volatile unsigned count;
};
static_assert(sizeof(HandlePair) == 8);
static_assert(offsetof(HandleDirectory, first) == 4);
static_assert(offsetof(HandleDirectory, count) == 12);
unsigned FindHandle(race::RacerInfo* racer) {
    const unsigned identity = static_cast<volatile race::RacerInfo*>(racer)->racerHandle;
    if (identity == 0) return 0;
    auto* const directory = reinterpret_cast<HandleDirectory*>(NFS_AT(bss_0092FEB0));
    const unsigned count = directory->count;
    const unsigned first = directory->first;
    auto* const pair = static_cast<HandlePair*>(stl::FindPairByKey_5d51f0(
        reinterpret_cast<void*>(first),
        reinterpret_cast<void*>(first + count * 8u), identity));
    return pair == nullptr ? 0u : pair->handle;
}
unsigned CountAtLap(race::RaceStatus* status, volatile unsigned& actualLap) {
    unsigned reached = 0;
    unsigned index = 0;
    if (Count(status) <= 0) return reached;
    do {
        auto* const racer = RacerAt(status, index);
        const unsigned lap = actualLap;
        if (static_cast<volatile race::RacerInfo*>(racer)->lapIndex >= Signed(lap))
            ++reached;
        ++index;
    } while (Signed(index) < Count(status));
    return reached;
}
} // namespace

struct ScriptRacerProgress::EliminationNotice {
    race::RacerInfo* racer;
    void* allocation;
    bool armed;
};
void ScriptRacerProgress::ConstructEliminationNotice(void* context) {
    auto& notice = *static_cast<EliminationNotice*>(context);
    race::RacerInfo* const racer = notice.racer;
    notice.allocation = message::EventArena::Allocate(12);
    notice.armed = true;
    if (notice.allocation != nullptr)
        ::nfs::message::EventRecordStorage::InitializeOne(
            notice.allocation,
            NFS_AT_INT(rdata_008A6DC0, __builtin_offsetof(::nfs::copy::Rdata_008A6DC0, field_0C)),
            racer);
    notice.armed = false;
}
void ScriptRacerProgress::UnwindEliminationNotice(void* context) {
    auto& notice = *static_cast<EliminationNotice*>(context);
    if (!notice.armed) return;
    notice.armed = false;
    // Native8766C0 accounts the held allocation on construction unwind only.
    message::EventArena::Account(notice.allocation);
}

void ScriptRacerProgress::CompleteLapIncoming(volatile unsigned* arguments) {
    const unsigned identity = arguments[0];
    const unsigned index = static_cast<unsigned>(attrib::Game_GetRacerIndex(identity)) - 1u;
    race::RaceStatus* const status = CurrentLapRace();
    auto* const racer = RacerAt(status, index);
    const long double elapsed = racer->lapTimer.Elapsed();
    const unsigned row = static_cast<unsigned>(
        static_cast<volatile race::RacerInfo*>(racer)->lapIndex);
    // Native611897 narrows once after the row read and before the grid callback.
    volatile float sample = elapsed;
    const float lapTime = sample;
    race::StoreGridCell_5dc260(status, row, index, lapTime);
    const unsigned completedLap = arguments[1];
    racer->StartLap(Signed(completedLap + 1u));
    CurrentLapRace()->SortStandings();

    race::RaceStatus* const current = CurrentLapRace();
    if (current == nullptr) return;
    const race::RaceParameters* const parameters = Parameters(current);
    if (parameters == nullptr || parameters->RaceType() != 3) return;
    // The native qualification uses current race, while settings and both walks
    // use the original held status. Each settings query reloads its descriptor.
    const unsigned perLap = Parameters(status)->KnockoutsPerLap();
    const unsigned starters = Parameters(status)->Count<0x5839fa1au>();
    const unsigned expected = starters + 1u - perLap * completedLap;
    if (CountAtLap(status, arguments[1]) != expected) return;

    unsigned position = 0;
    if (Count(status) <= 0) return;
    do {
        auto* const other = RacerAt(status, position);
        if (static_cast<volatile race::RacerInfo*>(other)->stopFlags[0] == 0) {
            const unsigned lap = arguments[1];
            if (static_cast<volatile race::RacerInfo*>(other)->lapIndex < Signed(lap)) {
                RaceParticipantCommands::KnockoutRacer(reinterpret_cast<void*>(FindHandle(other)));
                EliminationNotice notice{other, nullptr, false};
                platform::RunWithRuntimeCleanup(ConstructEliminationNotice,
                    UnwindEliminationNotice, &notice);
            }
        }
        ++position;
    } while (Signed(position) < Count(status));
}

bool ScriptRacerProgress::AllFinished() {
    if (Count(CurrentLapRace()) <= 0) return true;
    unsigned index = 0;
    do {
        auto* const racer = static_cast<volatile race::RacerInfo*>(
            RacerAt(CurrentLapRace(), index));
        if (racer->finished == 0 && racer->stopFlags[0] == 0 &&
            racer->stopFlags[1] == 0 && racer->stopFlags[2] == 0 &&
            racer->stopFlags[3] == 0) return false;
        ++index;
    } while (Signed(index) < Count(CurrentLapRace()));
    return true;
}

} // namespace nfs::lua
