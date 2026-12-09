#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/car/powertrain/drivetrain_speedometer.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "game/car/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstdint>

namespace nfs::attrib {
long double Physics_Info_Torque(void*, float);
}

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) RawWord { volatile unsigned bits; };
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Zero() { return Constant(NFS_AT(sharedFloatZero)); }
float One() { return Constant(NFS_AT(sharedUnitAndBaseInterface)); }
float Read(volatile unsigned& word) {
    return std::bit_cast<float>(static_cast<unsigned>(word));
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline void Observed(bool& value) {
    asm volatile("" : "+r"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile unsigned& word, long double value) {
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
}
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
const volatile RawWord* Sample(TrafficEngineRecord* held, unsigned index) {
    const unsigned count = attrib::ArrayGetCount(&held->brakingSamples);
    if (index >= count) {
        return static_cast<const RawWord*>(attrib::DefaultValuePtr(4));
    }
    const unsigned address = static_cast<unsigned>(
        reinterpret_cast<std::uintptr_t>(held)) + index * 4u + 0x44u;
    return reinterpret_cast<const volatile RawWord*>(address);
}

// Per-call interpolation state. Only incoming aliases the two original formals;
// fraction is the private native F32 word, not an additional curve rounding.
struct TrafficBrakeCurve {
    EngineTraffic& engine;
    TrafficBrakeArguments& incoming;
    unsigned last;
    unsigned index;
    float fraction;

    long double Locate() {
        TrafficEngineRecord* const record = engine.simulationRecord;
        long double lower = record->idleRpm;
        Ordered(lower);
        long double top = record->brakingStartRpm;
        Ordered(top);
        long double middle = record->redlineRpm;
        Ordered(middle);
        const unsigned lowerBits = reinterpret_cast<const volatile RawWord*>(
            &record->idleRpm)->bits;
        const float probe = Read(incoming.position);
        long double placed = probe < middle ?
            static_cast<long double>(Read(incoming.position)) : middle;
        if (std::bit_cast<float>(lowerBits) > placed) {
            placed = std::bit_cast<float>(lowerBits);
        }
        long double distance = placed - lower;
        Ordered(distance);
        const long double span = top - lower;
        long double ratio = distance / span;
        Ordered(ratio);
        incoming.position = last;
        long double product = ratio * static_cast<long double>(
            static_cast<unsigned>(incoming.position));
        Ordered(product);
        // 6A3071 calls the same native _ftol owner as racer braking.
        index = static_cast<unsigned>(math::IntegerConversion::ToInt64(product));
        incoming.position = index;
        long double integral = static_cast<long double>(
            static_cast<unsigned>(incoming.position));
        Ordered(integral);
        TrafficEngineRecord* held = engine.simulationRecord;
        asm volatile("" : "+r"(held) : : "memory");
        fraction = Narrow(product - integral);
        return ReadFirst(held);
    }

    long double ReadFirst(TrafficEngineRecord* held) {
        const unsigned first = Sample(held, index)->bits;
        incoming.position = first;
        const unsigned next = index + 1u;
        const unsigned neighbour = next < last ? next : last;
        TrafficEngineRecord* const current = engine.simulationRecord;
        const unsigned secondBits = Sample(current, neighbour)->bits;
        long double blended = std::bit_cast<float>(secondBits);
        Ordered(blended);
        // Array/default callbacks may overwrite the original first-sample word.
        blended -= Read(incoming.position);
        Ordered(blended);
        blended *= fraction;
        Ordered(blended);
        blended += Read(incoming.position);
        Publish(incoming.position, blended);
        return blended;
    }

    long double Scale(long double blended) {
        bool belowOne = blended < One();
        Observed(belowOne);
        long double selected;
        if (!belowOne) {
            selected = One();
        } else {
            const float rounded = Read(incoming.position);
            selected = Zero() > Read(incoming.position) ? Zero() : rounded;
        }
        long double answer = selected * Read(incoming.scale);
        Ordered(answer);
        return -answer;
    }
};
}  // namespace

long double EngineTraffic::HorsePower() {
    const unsigned rpm = displayRpmBits;
    long double torque = attrib::Physics_Info_Torque(
        &engineCollection, std::bit_cast<float>(rpm));
    torque *= Constant(NFS_AT(rdata_008A938C));
    Ordered(torque);
    torque *= throttle;
    Ordered(torque);
    torque *= displayRpm;
    Ordered(torque);
    torque *= Constant(NFS_AT(rdata_008AAE88));
    Ordered(torque);
    return torque * Constant(NFS_AT(sharedFloat0p00019040366));
}

long double EngineTraffic::TorquePoint(unsigned rpmBits) {
    return attrib::Physics_Info_Torque(&engineCollection,
                                     std::bit_cast<float>(rpmBits)) *
           Constant(NFS_AT(rdata_008A938C));
}

long double EngineTraffic::BrakingTorque(TrafficBrakeArguments& incoming) {
    TrafficEngineRecord* const initial = simulationRecord;
    const unsigned count = attrib::ArrayGetCount(&initial->brakingSamples);
    if (count <= 1u) {
        TrafficEngineRecord* const current = simulationRecord;
        const volatile RawWord* const sample = Sample(current, 0);
        long double scale = Read(incoming.scale);
        Ordered(scale);
        long double answer = scale * std::bit_cast<float>(
            static_cast<unsigned>(sample->bits));
        Ordered(answer);
        return -answer;
    }
    TrafficBrakeCurve curve{*this, incoming, count - 1u, 0u, 0.0f};
    const long double blended = curve.Locate();
    return curve.Scale(blended);
}

long double EngineTraffic::ReadSpeedometer() {
    auto& gears = *reinterpret_cast<TrafficGearMeter*>(&transmission);
    const unsigned gear = gears.Gear();
    auto& torque = *reinterpret_cast<TrafficRpmMeter*>(&torqueListener);
    volatile float rpm = torque.Rpm();
    return DrivetrainSpeedometer::Read(
        &transmissionCollection, &engineCollection, &inductionCollection,
        std::bit_cast<unsigned>(static_cast<float>(rpm)), gear, 0u);
}
}  // namespace nfs::car
