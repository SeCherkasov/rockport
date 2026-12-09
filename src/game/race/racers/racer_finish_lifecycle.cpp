#include "game/race/racers/racer_finish_statistics_internal.h"
#include "game/race/racers/racer_gameplay.h"
#include "game/math/legacy/rawmath.h"
#include "game/sim/clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}
namespace nfs::race {
namespace {
struct FinishVehicle;
using ReadFinishVelocity = void NFS_THISCALL(FinishVehicle*, float* velocity);
struct FinishVehicleTable {
    unsigned unk_00[26];
    ReadFinishVelocity* velocity;
};
struct __attribute__((may_alias)) FinishVehicle {
    FinishVehicleTable* volatile table;
};
struct __attribute__((may_alias)) RacerRegistryEntry {
    unsigned key;
    FinishVehicle* vehicle;
};
struct __attribute__((may_alias)) RacerRegistry {
    unsigned unk_00;
    unsigned char* volatile entries;
    unsigned unk_08;
    unsigned volatile count;
};
static_assert(offsetof(FinishVehicleTable, velocity) == 0x68);
static_assert(sizeof(RacerRegistryEntry) == 8);
static_assert(offsetof(RacerRegistry, entries) == 4);
static_assert(offsetof(RacerRegistry, count) == 0x0c);
static_assert(sizeof(RacerRegistry) == 0x10);

void StopRaceClock(volatile RacerInfo& racer) {
    long double elapsed;
    if (racer.raceTimer.running != 0) {
        const long double now = sim::SimulationClock::ElapsedSeconds();
        const long double sinceStart = now - racer.raceTimer.startedAt;
        elapsed = sinceStart + racer.raceTimer.accumulated;
    } else {
        // The inactive path also loads and stores through x87, not a raw copy.
        elapsed = racer.raceTimer.accumulated;
    }
    detail::PublishFinishBits(racer.raceTimer.accumulated,
                              detail::RoundFinishTime(elapsed));
    racer.raceTimer.running = 0;
}
FinishVehicle* FindFinishVehicle(unsigned key) {
    auto& registry = *reinterpret_cast<RacerRegistry*>(NFS_AT(bss_0092FEB0));
    const unsigned count = registry.count;
    unsigned char* const first = registry.entries;
    const unsigned last = reinterpret_cast<unsigned>(first) + count * 8u;
    auto* const entry = static_cast<RacerRegistryEntry*>(stl::FindPairByKey_5d51f0(
        first, reinterpret_cast<void*>(last), key));
    return entry != nullptr ? entry->vehicle : nullptr;
}
void CaptureFinishSpeed(volatile RacerInfo& racer, FinishVehicle& vehicle) {
    FinishVehicleTable* const table = vehicle.table;
    float velocity[3];
    table->velocity(&vehicle, velocity);
    // Native squares Z, then X, then Y; only the complete sum rounds to F32.
    const float speed = RacerFinishSpeed(velocity);
    detail::PublishFinishBits(racer.finishSpeed, __builtin_bit_cast(unsigned, speed));
}
}  // namespace

void RacerInfo::FinishRace() {
    volatile RacerInfo& racer = *this;
    StopRaceClock(racer);
    const unsigned key = racer.racerHandle;
    racer.finished = 1;
    if (key == 0) return;
    FinishVehicle* const vehicle = FindFinishVehicle(key);
    if (vehicle != nullptr) CaptureFinishSpeed(racer, *vehicle);
}

// 0x005E97B0: native thiscall, no stack arguments, bare RET and no EH credit.
void NFS_THISCALL FinishRace_5e97b0(void* self) {
    static_cast<RacerInfo*>(self)->FinishRace();
}
}  // namespace nfs::race
NFS_BIND_CODE(0x005e97b0, nfs::race::FinishRace_5e97b0);
NFS_DIAGNOSTIC_CODE(0x005e97b0, nfs::race::FinishRace_5e97b0);
