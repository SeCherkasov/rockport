#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/sim/object_index_storage.h"
#include "game/math/scalar/near_zero.h"
#include "game/ai/racing/race_action_potentials.h"
#include "game/ai/racing/vehicle_nos_potential.h"
#include "game/ai/racing/race_potential_roster.h"
#include "game/car/physics/vehicle_grip_query.h"
#include "game/math/scalar/interval.h"

namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* DefaultValuePtr(unsigned);
}
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
using namespace race_potentials;

// BESP is the native frame after its three saves, 0x0042845F. The same
// physical cells are deliberately reused by each provider's output packet.
struct AIActionRace::PotentialFrame {
    float scratch;                 // BESP+0x0c: skill, NOS range, speed
    float minimum[3];              // BESP+0x10: minimum grip, own NOS, minimum speed
    float own[3];                  // BESP+0x1c: extents, own grip, minimum NOS
    unsigned found;                // BESP+0x28: low byte only
};

void AIActionRace::ComputePotentials() {
    const RacePotentialQueries queries{
        nullptr,
        [](void*) { auto* race = CurrentRace(); return race != nullptr && race->parameters != nullptr && Live(race->kind) == 2; },
        [](void*) { return Players(); },
        [](void*) { return Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address() + 0x6c); }
    };
    RacePotentialRuntime runtime{
        Live(field_3c), Live(field_74), Live(engagedWithOpponent), Live(fleePursuitGoal),
        Live(speedCatchup), Live(gripCatchup), Live(accelerationCatchup),
        Live(nosRange), Live(nosRatio), Live(nosCapacity), Live(minimumGrip), Live(maximumGrip), Live(maximumSpeed),
        queries, LegacyVehiclePotentialServices()
    };
    ComputeRacePotentials(runtime);
}

void AIActionRace::ReadPotentialRamps(PotentialFrame& frame) {
    RaceState* const race = CurrentRace();
    if (race == nullptr || race->parameters == nullptr || Live(race->kind) != 2) {
        Live(speedCatchup) = 0.0f;
        Live(gripCatchup) = 0.0f;
        Live(accelerationCatchup) = 0.0f;
        return;
    }
    auto* const racer = static_cast<Racer*>(Live(field_74));
    frame.scratch = 0.0f;
    if (racer != nullptr) {
        auto* const attributes = static_cast<Attributes*>(racer->table->attributes(racer));
        if (attributes != nullptr) {
            auto* const instance = static_cast<AttributeInstance*>(attributes->instance);
            if (instance != nullptr) {
                const void* value = attrib::GetValuePtr(&instance->collection, 0xb1ece070u, 0);
                if (value == nullptr) value = attrib::DefaultValuePtr(4);
                __builtin_memcpy(&frame.scratch, value, 4);
            }
        }
    }
    frame.own[0] = 0.0f;
    frame.own[1] = 0.0f;
    frame.own[2] = 0.0f;
    const unsigned first = Raw(frame.own[0]);
    const unsigned second = Raw(frame.own[1]);
    const unsigned third = Raw(frame.own[2]);
    void** const begin = Players();
    // Only AL of this word is meaningful, as at 0x428502.
    *reinterpret_cast<unsigned char*>(&frame.found) = 0;
    unsigned inputFlag;
    asm volatile("movl %1,%0" : "=r"(inputFlag) : "m"(frame.found) : "memory");
    void** const end = PlayersEnd(begin);
    RacePotentialRoster::MaximumExtents(frame.own, begin, end,
        first, second, third, inputFlag);
    if (*reinterpret_cast<volatile unsigned char*>(&frame.found) == 0) return;
    const float skill = frame.scratch; // EDI holds this across all three ramps.
    Live(accelerationCatchup) = Rounded(math::InverseLerp_401ae0(skill, frame.own[2], 1.0f));
    Live(gripCatchup) = Rounded(math::InverseLerp_401ae0(skill, frame.own[1], 1.0f));
    Live(speedCatchup) = Rounded(math::InverseLerp_401ae0(skill, frame.own[0], 1.0f));
}

void AIActionRace::ReadPotentialGrip(PotentialFrame& frame) {
    car::VehicleGripQuery::Measure(frame.own, Live(field_3c));
    const unsigned first = Raw(frame.own[0]);
    const unsigned second = Raw(frame.own[1]);
    const unsigned validity = Raw(frame.own[2]);
    void** const begin = Players();
    RacePotentialRoster::MinimumGrip(frame.minimum, begin, PlayersEnd(begin),
        first, second, validity);
    // The vehicle argument of the following NOS constructor is captured
    // before either grip publication at 0x4285BE; callbacks may have changed it.
    void* const vehicle = Live(field_3c);
    Live(minimumGrip) = Blend(frame.own[0], frame.minimum[0], Live(gripCatchup));
    Live(maximumGrip) = Blend(frame.own[1], frame.minimum[1], Live(gripCatchup));
    VehicleNosPotential::Query(reinterpret_cast<VehicleNosPotentialResult*>(frame.minimum), vehicle);
}

void AIActionRace::ReadPotentialNos(PotentialFrame& frame) {
    const unsigned second = Raw(frame.minimum[1]);
    const unsigned first = Raw(frame.minimum[0]);
    const unsigned count = Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address() + 0x6c);
    void** const begin = Players();
    RacePotentialRoster::MinimumNos(frame.own, begin, begin + count, first, second);
    // AL is captured before the interpolation and its publication.
    const unsigned char engaged = Live(engagedWithOpponent);
    frame.scratch = Blend(frame.minimum[0], frame.own[0], Live(accelerationCatchup));
    Live(nosRange) = frame.scratch;
    if (engaged != 0 || Live(fleePursuitGoal) != 0) {
        Live(nosRatio) = 1.0f;
        Live(nosCapacity) = frame.minimum[1];
    } else if (Above(frame.minimum[1], math::nearZeroThreshold) &&
               Above(frame.scratch, Scalar(NFS_AT(sharedFloatZero)))) {
        // Keep both quotients wide until their product is rounded at +0x90.
        Live(nosCapacity) = frame.minimum[1];
        float ratio;
        asm volatile("flds %[range]\n\tfdivs %[ownFirst]\n\t"
                     "flds %[leastSecond]\n\tfdivs %[ownSecond]\n\t"
                     "fmulp %%st,%%st(1)\n\tfstps %[ratio]"
                     : [ratio] "=m"(ratio)
                     : [range] "m"(frame.scratch), [ownFirst] "m"(frame.minimum[0]),
                       [leastSecond] "m"(frame.own[1]), [ownSecond] "m"(frame.minimum[1])
                     : "st", "st(1)", "memory");
        Live(nosRatio) = ratio;
    } else {
        Live(nosRatio) = 0.0f;
        Live(nosCapacity) = 0.0f;
    }
}

void AIActionRace::ReadPotentialSpeed(PotentialFrame& frame) {
    auto* const vehicle = static_cast<Vehicle*>(Live(field_3c));
    frame.scratch = 0.0f;
    if (vehicle != nullptr) {
        auto* const speed = static_cast<Speed*>(stl::SortedFindValue8(
            vehicle->interfaces, CodeAddress<unsigned>(0x00403700u)));
        if (speed != nullptr) frame.scratch = Rounded(speed->table->maximum(speed));
    }
    const unsigned ownSpeed = Raw(frame.scratch);
    const unsigned count = Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address() + 0x6c);
    void** const begin = Players();
    RacePotentialRoster::MinimumSpeed(frame.minimum, begin, begin + count, ownSpeed);
    Live(maximumSpeed) = Blend(frame.scratch, frame.minimum[0], Live(speedCatchup));
}

long double AIActionRace::GetPotentialNos(volatile RaceNosArguments& arguments) {
    const RaceNosSource source{speedLimit, nosRange, nosRatio, nosCapacity, field_4c,
        [](void* object) {
            auto* engine = static_cast<Engine*>(object);
            return engine->table->capacity(engine);
        }};
    return PotentialRaceNos(arguments, source);
}
}  // namespace nfs::ai

#endif
