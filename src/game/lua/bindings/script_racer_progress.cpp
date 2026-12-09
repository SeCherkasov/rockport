#include "game/race/status/race_publication.h"
#include "game/lua/bindings/script_racer_progress.h"
#include "game/race/racers/racer_info.h"
#include "game/race/status/race_status.h"
#include "game/sim/interface_registry.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { int Game_GetRacerIndex(unsigned); }
namespace nfs::race { void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned); }
namespace nfs::stl { void* FindPairByKey_5d51f0(const void*, const void*, unsigned); }

namespace nfs::lua {
namespace {
race::RaceStatus* CurrentRace() {
    return *reinterpret_cast<race::RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
race::RacerInfo* RecordAt(unsigned index) {
    return static_cast<race::RacerInfo*>(race::RecordAt_5dbed0(CurrentRace(), index));
}
race::RacerInfo* RecordFor(void* racer) {
    const unsigned index = static_cast<unsigned>(
        attrib::Game_GetRacerIndex(reinterpret_cast<unsigned>(racer))) - 1u;
    return RecordAt(index);
}

// The script registry contains raw handle/object pairs, not owned objects.
struct __attribute__((may_alias)) SimulablePair { unsigned handle; void* object; };
struct __attribute__((may_alias)) SimulableRegistry {
    unsigned unk_00;
    volatile unsigned first;
    unsigned unk_08;
    volatile unsigned count;
};
static_assert(offsetof(SimulableRegistry, first) == 4);
static_assert(offsetof(SimulableRegistry, count) == 12);
static_assert(sizeof(SimulablePair) == 8);
void* ResolveElement(unsigned handle) {
    if (handle == 0) return nullptr;
    auto& registry = *reinterpret_cast<SimulableRegistry*>(NFS_AT(bss_0092FEB0));
    const unsigned count = registry.count;
    const unsigned first = registry.first;
    auto* const pair = static_cast<SimulablePair*>(stl::FindPairByKey_5d51f0(
        reinterpret_cast<void*>(first), reinterpret_cast<void*>(first + count * 8u), handle));
    return pair == nullptr ? nullptr : static_cast<volatile SimulablePair*>(pair)->object;
}
struct Driver;
using DriverQuery = unsigned NFS_THISCALL(Driver*);
struct DriverTable { unsigned unk_00[22]; DriverQuery* volatile isAI; };
struct __attribute__((may_alias)) Driver { DriverTable* volatile table; };
struct __attribute__((may_alias)) Simulable {
    unsigned unk_00;
    sim::InterfaceRegistry* volatile interfaces;
};
static_assert(offsetof(DriverTable, isAI) == 0x58);
static_assert(offsetof(Simulable, interfaces) == 4);
} // namespace

race::RacerInfo* ScriptRacerProgress::Record(unsigned position) {
    return RecordAt(position - 1u);
}

void* ScriptRacerProgress::Character(unsigned position) {
    // Native604DF1 reads the returned record without a null fallback.
    return static_cast<volatile race::RacerInfo*>(Record(position))->driver;
}

void* ScriptRacerProgress::Element(int position) {
    auto* const record = RecordAt(static_cast<unsigned>(position) - 1u);
    return ResolveElement(static_cast<volatile race::RacerInfo*>(record)->racerHandle);
}

void ScriptRacerProgress::CompleteChallenge(void* racer) {
    if (racer == nullptr) return;
    race::RacerInfo::MarkChallengeComplete(RecordFor(racer));
}

void ScriptRacerProgress::DetachCamera(void* racer) {
    if (racer == nullptr) return;
    static_cast<volatile race::RacerInfo*>(RecordFor(racer))->unk_22[0] = 1;
}

void ScriptRacerProgress::ReachCheckpointIncoming(volatile unsigned* arguments) {
    const unsigned racer = arguments[0];
    const unsigned index = static_cast<unsigned>(attrib::Game_GetRacerIndex(racer)) - 1u;
    auto* const record = RecordAt(index);
    const long double elapsed = record->checkpointTimer.Elapsed();
    const unsigned lap = static_cast<volatile race::RacerInfo*>(record)->lapIndex;
    // Native61181F rounds the wide timer reply once before callback arguments.
    volatile float sample = elapsed;
    const float time = sample;
    race::RaceStatus* const status = CurrentRace();
    const unsigned checkpoint = arguments[1];
    status->SetCheckpointTime(lap, checkpoint, index, time);
    record->StartCheckpoint(__builtin_bit_cast(int, checkpoint));
}

bool ScriptRacerProgress::IsHuman(int position) {
    auto* const record = RecordAt(static_cast<unsigned>(position) - 1u);
    const unsigned handle = static_cast<volatile race::RacerInfo*>(record)->racerHandle;
    // Missing handles/pairs preserve the original null+4 access, not a new guard.
    auto* const object = static_cast<Simulable*>(::nfs::Opaque(ResolveElement(handle)));
    auto* const driver = static_cast<Driver*>(object->interfaces->Find(CodeAddress(0x004040e0u)));
    if (driver == nullptr) return false;
    DriverTable* const table = driver->table;
    return table->isAI(driver) == 0;
}
} // namespace nfs::lua
