#include "game/ai/racing/acceleration_potential.h"
#include "game/ai/racing/race_potential_roster.h"
#include "game/math/sampling/sample_table.h"
#include <bit>
#if defined(__i386__)
#include "game/ai/racing/race_action_potentials.h"
#include "game/attrib/instances/default_value.h"
#include "game/math/legacy/table.h"
namespace nfs::attrib { void* NFS_THISCALL GetValuePtr(void*, unsigned, int); }
#endif

namespace nfs::ai {
namespace {
constexpr float kNormalAccelerationSamples[] = {0.65f, 1.0f};
constexpr float kBoostedAccelerationSamples[] = {0.82f, 1.0f};
constexpr math::SampleTable kNormalAcceleration{2, 0, 1, 1, kNormalAccelerationSamples};
constexpr math::SampleTable kBoostedAcceleration{2, 0, 1, 1, kBoostedAccelerationSamples};
}

math::Calculation PotentialRaceAcceleration(volatile RaceAccelerationArguments& arguments,
                                            const RaceAccelerationSource& source) {
    const unsigned key = arguments.sample.bits;
    const float sampled = static_cast<float>(source.sample(source.action, key));
    void** begin = source.players(source.action);
    void** end = source.playersEnd(source.action, begin);
    unsigned limits[2];
    RacePotentialRoster::MinimumInterfaceLimit(limits, begin, end, key, std::bit_cast<unsigned>(sampled));
    const float minimum = std::bit_cast<float>(limits[1]);
    const float blended = math::WithPrecision([&]<class Real>() {
        return static_cast<float>((Real(sampled) - minimum) * source.catchup + minimum);
    });
    arguments.sample.bits = source.strengthBits(source.action);
    if (source.raceEnhanced(source.action)) arguments.sample.value = arguments.sample.value * 2.0f;
    else if (source.driverEnhanced(source.action)) arguments.sample.value = arguments.sample.value * 1.5f;
    const float curveKey = arguments.curve;
    const auto& curve = (arguments.boost.bits & 0xffu) ? kBoostedAcceleration : kNormalAcceleration;
    arguments.curve = static_cast<float>(curve.Sample(curveKey));
    arguments.range.value = (arguments.range.bits & 0xffu) ? source.nosRange + 1.0f : 1.0f;
    const bool hasBody = source.hasBody(source.action);
    arguments.boost.value = 1.0f;
    float carried = 0.0f;
    if (hasBody && source.bodyActive(source.action)) {
        float acceleration[3] = {0.0f, minimum, 0.0f};
        source.acceleration(source.action, acceleration);
        carried = acceleration[1] * -0x1.39eb86p+3f;
    }
    float boostKey;
    if (source.boostKey(source.action, boostKey)) {
        arguments.boost.value = static_cast<float>(source.boostValue(source.action, boostKey));
    }
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real value = Real(arguments.boost.value) * arguments.range.value * arguments.curve *
                           arguments.sample.value * blended + carried;
        return value > 0 ? value : Real(0);
    });
}

#if defined(__i386__)
using namespace race_potentials;
long double AIActionRace::GetPotentialAcceleration(volatile RaceAccelerationArguments& arguments) {
    const RaceAccelerationSource source{
        this, Live(accelerationCatchup), Live(nosRange),
        [](void* action, unsigned key) {
            auto* driver = Driving(*static_cast<AIActionRace*>(action));
            return driver->table->sample(driver, key);
        },
        [](void*) { return Players(); },
        [](void*, void** begin) { return PlayersEnd(begin); },
        [](void* action) {
            auto* driver = Driving(*static_cast<AIActionRace*>(action));
            void* collection = driver->table->collection(driver);
            const void* value = attrib::GetValuePtr(collection, 0xcc320329u, 0);
            if (!value) value = attrib::DefaultValuePtr(4);
            unsigned bits;
            __builtin_memcpy(&bits, value, sizeof(bits));
            return bits;
        },
        [](void* action) {
            if (!Live(static_cast<AIActionRace*>(action)->engagedWithOpponent)) return false;
            auto* race = CurrentRace();
            return race && Live(race->enhanced);
        },
        [](void* action) {
            auto& self = *static_cast<AIActionRace*>(action);
            auto* driver = Driving(self);
            if (!driver->table->mode(driver)) return false;
            driver = Driving(self);
            auto* mode = static_cast<Mode*>(driver->table->mode(driver));
            return mode->table->enhanced(mode) != 0;
        },
        [](void* action) { return Live(static_cast<AIActionRace*>(action)->field_48) != nullptr; },
        [](void* action) {
            auto* state = static_cast<VehicleState*>(Live(static_cast<AIActionRace*>(action)->field_3c));
            return state->table->state(state) == 1;
        },
        [](void* action, float* values) {
            auto* body = static_cast<Body*>(Live(static_cast<AIActionRace*>(action)->field_48));
            body->table->acceleration(body, values);
        },
        [](void* action, float& key) {
            auto* holder = static_cast<Holder*>(Live(static_cast<AIActionRace*>(action)->field_54));
            if (!holder) return false;
            key = Rounded(holder->table->value(holder));
            return true;
        },
        [](void*, float key) {
            return math::TableGetValue_6533b0(reinterpret_cast<void*>(NFS_AT(data_008EB40C)), key);
        },
    };
    return PotentialRaceAcceleration(arguments, source);
}
#endif
} // namespace nfs::ai
