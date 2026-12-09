#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/interface_list_storage.h"
#include "game/sim/cinematic_storage.h"
#include "game/ai/navigation/traffic_observer_registry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/race/status/race_publication.h"
#include "game/ai/navigation/traffic_population_internal.h"

#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { float Clamp_401d70(float, float, float); }
namespace nfs::stl {
unsigned NFS_THISCALL AITrafficManager_PatternMap_Find(void*, unsigned);
}
namespace nfs::world {
void* NFS_THISCALL TrackPathManager_FindZone(void*, const float*, int, void*);
}

namespace nfs::ai::detail {
constinit array::Array trafficObserverRegistry{};
}

namespace nfs::ai::traffic_population {
using WideClamp = long double(float, float, float);
using Observer = unsigned char NFS_THISCALL(void*, void*, void*);

long double DensityPercentage(int percentage) {
    const unsigned value = Rounded(static_cast<long double>(percentage) *
        Float(Raw(NFS_AT(earlySharedFloat0p01))));
    // The percentage is rounded once into the first cdecl argument. The clamp
    // returns ST0 without introducing a second F32 result boundary here.
    return Named<WideClamp>(reinterpret_cast<WideClamp*>(&math::Clamp_401d70))(
        Float(value), 0.0f, 1.0f);
}

void AddObserver(ObserverSample& sample) {
    // Each component and the count have their own native FSTP32 boundary.
    asm volatile(
        "flds 80(%[s])\n\tfadds 8(%[s])\n\tfstps 8(%[s])\n\t"
        "flds 12(%[s])\n\tfadds 84(%[s])\n\tfstps 12(%[s])\n\t"
        "flds 88(%[s])\n\tfadds 16(%[s])\n\tfstps 16(%[s])\n\t"
        "flds 0(%[s])\n\tfadds %[one]\n\tfstps 0(%[s])"
        : "+m"(sample)
        : [s] "r"(&sample), [one] "m"(Raw(NFS_AT(sharedUnitAndBaseInterface)))
        : "st", "memory");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* ObserverZone(ObserverSample& sample) {
    volatile unsigned frameAnchor = 0;
    void* zone;
    // 4308B5..4308DD: the three-word zone packet spans publication of both
    // coordinates. Its point is the former count cell; inverse remains wide.
    asm volatile(
        "flds %[one]\n\tpush $0\n\tfdivs (%%ebx)\n\t"
        "push $9\n\tpush %%ebx\n\tmov $" NFS_ASM_AT(nfs_track_path_manager, +0x0, 0x009aa540) ",%%ecx\n\t"
        "flds 8(%%ebx)\n\tfmul %%st(1),%%st\n\tfxch %%st(1)\n\t"
        "fmuls 16(%%ebx)\n\tfstps (%%ebx)\n\tfchs\n\tfstps 4(%%ebx)\n\t"
        "call %P[zone]"
        : "=a"(zone), "+m"(frameAnchor), "+m"(sample)
        : "b"(&sample), [one] "m"(Raw(NFS_AT(sharedUnitAndBaseInterface))),
          [zone] "i"(&world::TrackPathManager_FindZone)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return zone;
}
}  // namespace nfs::ai::traffic_population

namespace nfs::ai {
using namespace traffic_population;

long double AITrafficManager::PopulationDensity() {
    if (Raw(::nfs::sim::CinematicDirectorAddress()) != 0u)
        return Float(Raw(NFS_AT(sharedFloatZero)));
    void* const gate = Pointer(Raw(NFS_AT(bss_0092C67C)));
    if (gate != nullptr && Slot<Flag>(gate, 0x14u)(gate) != 0u)
        return Float(Raw(NFS_AT(sharedFloatZero)));
    if (Raw(NFS_AT(bss_00926064)) != 0u && Raw(NFS_AT(bss_00926094)) == 0u)
        return DensityPercentage(Signed(Raw(NFS_AT(bss_00926090))));

    auto* const race = reinterpret_cast<RacePopulationSettings*>(
        Raw(::nfs::race::PublishedRaceStatus::Address()));
    long double density = Float(Raw(NFS_AT(sharedFloatZero)));
    if (race != nullptr) {
        const int mode = race->mode;
        if (mode == 1)
            density = DensityPercentage(race->percentage);
        else if (mode == 0)
            density = Float(Raw(NFS_AT(sharedUnitAndBaseInterface)));
    }
    // Re-read after the clamp callback, preserving its wide ST0 answer.
    if (Raw(NFS_AT(pursuitParticipantRegistry, 0xcu)) != 0u)
        density *= Float(Raw(NFS_AT(sharedFloatThreeQuarters)));
    return density;
}

bool AITrafficManager::SelectRacePopulationPattern() {
    auto* const race = reinterpret_cast<RacePopulationSettings*>(
        Raw(::nfs::race::PublishedRaceStatus::Address()));
    if (race == nullptr || race->mode != 1) return false;
    void* const pattern = race->pattern;
    if (pattern == nullptr) return false;
    SetTrafficPattern(this, Address(pattern));
    return true;
}

void AITrafficManager::SelectObserverPopulationPattern() {
    ObserverSample sample;
    sample.sum[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    sample.sum[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    sample.sum[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    unsigned cursor = Raw(TrafficObserverDataAddress());
    const unsigned firstCount = Raw(TrafficObserverCountAddress());
    sample.count = 0u;
    if (cursor == cursor + firstCount * 4u) return;
    do {
        void* const observer = Pointer(Raw(cursor));
        if (Slot<Observer>(observer, 0u)(observer, sample.matrix, sample.vector) != 0u)
            AddObserver(sample);
        // The observer callback may replace both bounds. Native LEA/ADD wrap.
        const unsigned base = Raw(TrafficObserverDataAddress());
        const unsigned count = Raw(TrafficObserverCountAddress());
        cursor += 4u;
        if (cursor == base + count * 4u) break;
    } while (true);

    unsigned short status;
    asm volatile("flds %[count]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "=a"(status)
        : [count] "m"(sample.count), [zero] "m"(Raw(NFS_AT(sharedFloatZero)))
        : "st", "memory");
    if ((status & 0x4100u) != 0u) return;
    void* const zone = ObserverZone(sample);
    if (zone == nullptr) return;
    const unsigned pattern = stl::AITrafficManager_PatternMap_Find(
        Pointer(Address(this) + 0xa4u), Raw(Address(zone) + 0x30u));
    SetTrafficPattern(this, pattern);
}

int NFS_THISCALL AITrafficManager::ChoosePopulationPattern(AITrafficManager* self) {
    self->populationPatternTimer = 0.5f;
    if (!self->SelectRacePopulationPattern()) self->SelectObserverPopulationPattern();
    return self->populationPatternHandle.collection != nullptr ? 1 : 0;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0041ec20, nfs::ai::AITrafficManager::PopulationDensity);
NFS_DIAGNOSTIC_CODE(0x0041ec20, nfs::ai::AITrafficManager::PopulationDensity);
NFS_BIND_CODE(0x004307c0, nfs::ai::AITrafficManager::ChoosePopulationPattern);
NFS_DIAGNOSTIC_CODE(0x004307c0, nfs::ai::AITrafficManager::ChoosePopulationPattern);
