#include "game/ai/racing/race_potential_computation.h"
#include "game/ai/racing/race_potential_roster.h"
#include "game/ai/racing/potential_arithmetic.h"
#include "game/math/scalar/interval.h"
#include "game/math/scalar/near_zero.h"
#include <bit>
#if defined(__i386__)
#include "game/car/physics/vehicle_grip_query.h"
#include "game/ai/racing/vehicle_nos_potential.h"
#endif
namespace nfs::ai {
namespace {
unsigned Bits(const float& value) { return std::bit_cast<unsigned>(value); }
float Blend(float own, float minimum, const volatile float& ramp) {
    return math::WithPrecision([&]<class Real>() {
        using A = potential_detail::Arithmetic<Real>;
        return static_cast<float>(
            A::AddMemory(A::MultiplyMemory(A::SubtractMemory(A::Load(own), minimum), ramp), minimum));
    });
}
float Skill(void* object, const VehiclePotentialServices& services) {
    float result = 0;
    auto* const racer = static_cast<potential_interfaces::Racer*>(object);
    if (racer == nullptr)
        return result;
    auto* const attributes = static_cast<potential_interfaces::Attributes*>(racer->table->attributes(racer));
    if (attributes == nullptr)
        return result;
    auto* const instance = static_cast<potential_interfaces::AttributeInstance*>(attributes->instance);
    if (instance == nullptr)
        return result;
    const void* value = services.value(services.context, &instance->collection, 0xb1ece070u, 0);
    if (value == nullptr)
        value = services.defaultValue(services.context, 4);
    __builtin_memcpy(&result, value, sizeof result);
    return result;
}
} // namespace
void ComputeRacePotentials(RacePotentialRuntime& runtime) {
    const auto& queries = runtime.queries;
    const auto& services = runtime.services;
    // These overlapping packets retain the original provider publication order.
    struct Frame {
        float scratch, minimum[3], own[3];
        unsigned found;
    } frame;
    if (!queries.rampsEnabled(queries.context)) {
        runtime.speedCatchup = 0;
        runtime.gripCatchup = 0;
        runtime.accelerationCatchup = 0;
    } else {
        frame.scratch = Skill(runtime.racer, services);
        frame.own[0] = frame.own[1] = frame.own[2] = 0;
        void** const begin = queries.players(queries.context);
        const unsigned count = queries.count(queries.context);
        RacePotentialRoster::MaximumExtents(frame.own, begin, begin + count, 0, 0, 0, 0);
        if ((frame.found & 255u) != 0) {
            const float skill = frame.scratch;
            runtime.accelerationCatchup = math::InverseLerp_401ae0(skill, frame.own[2], 1);
            runtime.gripCatchup = math::InverseLerp_401ae0(skill, frame.own[1], 1);
            runtime.speedCatchup = math::InverseLerp_401ae0(skill, frame.own[0], 1);
        }
    }
#if defined(__x86_64__)
    const RaceRosterQueries roster{
        const_cast<VehiclePotentialServices*>(&services),
        [](void* p, void* vehicle, void* output) {
            MeasureVehiclePotentialGrip(output, vehicle, *static_cast<VehiclePotentialServices*>(p));
        },
        [](void* p, void* vehicle, float* output) {
            MeasureVehiclePotentialNos(output, vehicle, *static_cast<VehiclePotentialServices*>(p));
        },
        [](void* p, void* vehicle, math::Calculation& value) {
            return ReadVehiclePotentialSpeed(vehicle, value, *static_cast<VehiclePotentialServices*>(p));
        }};
#endif
#if defined(__i386__)
    car::VehicleGripQuery::Measure(frame.own, runtime.vehicle);
#else
    MeasureVehiclePotentialGrip(frame.own, runtime.vehicle, services);
#endif
    unsigned first = Bits(frame.own[0]), second = Bits(frame.own[1]);
    const unsigned validity = *reinterpret_cast<const unsigned char*>(frame.own + 2);
    void** begin = queries.players(queries.context);
    unsigned count = queries.count(queries.context);
#if defined(__i386__)
    RacePotentialRoster::MinimumGrip(frame.minimum, begin, begin + count, first, second, validity);
#else
    RacePotentialRoster::MinimumGrip(frame.minimum, begin, begin + count, first, second, validity, roster);
#endif
    void* const vehicle = runtime.vehicle;
    runtime.minimumGrip = Blend(frame.own[0], frame.minimum[0], runtime.gripCatchup);
    runtime.maximumGrip = Blend(frame.own[1], frame.minimum[1], runtime.gripCatchup);
#if defined(__i386__)
    VehicleNosPotential::Query(reinterpret_cast<VehicleNosPotentialResult*>(frame.minimum), vehicle);
#else
    MeasureVehiclePotentialNos(frame.minimum, vehicle, services);
#endif
    first = Bits(frame.minimum[0]);
    second = Bits(frame.minimum[1]);
    count = queries.count(queries.context);
    begin = queries.players(queries.context);
#if defined(__i386__)
    RacePotentialRoster::MinimumNos(frame.own, begin, begin + count, first, second);
#else
    RacePotentialRoster::MinimumNos(frame.own, begin, begin + count, first, second, roster);
#endif
    const unsigned char engaged = runtime.engaged;
    frame.scratch = Blend(frame.minimum[0], frame.own[0], runtime.accelerationCatchup);
    runtime.nosRange = frame.scratch;
    if (engaged != 0 || runtime.fleeing != 0) {
        runtime.nosRatio = 1;
        runtime.nosCapacity = frame.minimum[1];
    } else if (frame.minimum[1] > math::nearZeroThreshold && frame.scratch > 0) {
        runtime.nosCapacity = frame.minimum[1];
        runtime.nosRatio = math::WithPrecision([&]<class Real>() {
            using A = potential_detail::Arithmetic<Real>;
            return static_cast<float>(A::Multiply(A::DivideMemory(A::Load(frame.scratch), frame.minimum[0]),
                                                  A::DivideMemory(A::Load(frame.own[1]), frame.minimum[1])));
        });
    } else {
        runtime.nosRatio = 0;
        runtime.nosCapacity = 0;
    }
    frame.scratch = 0;
    math::Calculation speed;
    if (ReadVehiclePotentialSpeed(runtime.vehicle, speed, services))
        frame.scratch = static_cast<float>(speed);
    first = Bits(frame.scratch);
    count = queries.count(queries.context);
    begin = queries.players(queries.context);
#if defined(__i386__)
    RacePotentialRoster::MinimumSpeed(frame.minimum, begin, begin + count, first);
#else
    RacePotentialRoster::MinimumSpeed(frame.minimum, begin, begin + count, first, roster);
#endif
    runtime.maximumSpeed = Blend(frame.scratch, frame.minimum[0], runtime.speedCatchup);
}
} // namespace nfs::ai
