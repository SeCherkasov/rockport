#include "game/car/suspension/suspension_differential.h"
#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#endif
#include <bit>

namespace nfs::math {
float AbsoluteValue(float);
float Clamp_401d70(float, float, float);
}

namespace nfs::car::drive_torque {
namespace {
union __attribute__((may_alias)) ScalarWord {
    volatile float value;
    volatile unsigned bits;
};
unsigned ReadBits(const volatile float& value) {
    return reinterpret_cast<const volatile ScalarWord*>(&value)->bits;
}
void PublishBits(volatile float& value, unsigned bits) {
    reinterpret_cast<volatile ScalarWord*>(&value)->bits = bits;
}
float Narrow(math::Calculation value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
float Zero() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
#else
    return 0.0f;
#endif
}
float One() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
#else
    return 1.0f;
#endif
}
float Threshold() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedVehicleAndMathEpsilon));
#else
    return 0.000001f;
#endif
}
math::Calculation Magnitude(float value) {
#if defined(__i386__)
    // Native68F039/68F056 use the returned ST0 directly, without an F32 spill.
    long double answer;
    asm volatile("" : "=t"(answer)
                 : "0"(::nfs::math::AbsoluteValue(value)) : "memory");
    return answer;
#else
    return ::nfs::math::AbsoluteValue(value);
#endif
}
}

struct DifferentialDemand {
    float lead;
    float drive;
    math::Calculation magnitude;
};

void Differential::PublishFixed() {
    math::WithPrecision([&]<class Real>() {
        const Real one = One();
        const unsigned heldBias = ReadBits(bias);
        const Real remainder = one - bias;
        PublishBits(split[0], heldBias);
        split[1] = Narrow(remainder);
    });
}

DifferentialDemand Differential::MeasureDemand(DifferentialArgument& argument) const {
    return math::WithPrecision([&]<class Real>() -> DifferentialDemand {
        const auto Wide = [](float value) -> Real { return value; };
        const Real remainder = Wide(One()) - bias;
        // Native68EFE5 overwrites the original incoming word before reading rate0.
        argument.remainder = Narrow(remainder);
        const float lead = Narrow(remainder * angular[0]);
        const Real exact = Wide(angular[1]) * bias;
        const float drive = Narrow(exact);
        const Real sum = exact + lead;
        const Real magnitude = sum < Wide(Zero()) ? -sum : sum;
        return {lead, drive, magnitude};
    });
}

void Differential::PublishDemand(const DifferentialDemand& demand,
                                DifferentialArgument& argument) {
    math::WithPrecision([&]<class Real>() {
        const auto Wide = [](float value) -> Real { return value; };
        if (!(demand.magnitude > Wide(Threshold()))) {
            const unsigned heldBias = ReadBits(bias);
            const unsigned heldRemainder = argument.bits;
            PublishBits(split[0], heldBias);
            PublishBits(split[1], heldRemainder);
            return;
        }
        const float inverse = Narrow(Wide(One()) / Real(demand.magnitude));
        const float slack = Narrow(Wide(One()) - factor);
        Real first = Real(Magnitude(demand.drive)) * inverse;
        first *= factor;
        const Real biasPart = Wide(slack) * bias;
        split[0] = Narrow(first + biasPart);

        Real second = Real(Magnitude(demand.lead)) * inverse;
        second *= factor;
        // Native68F069 reloads the physical remainder after the callbacks and
        // the first share publication; it is not a cached local copy.
        const Real restPart = Wide(slack) * argument.remainder;
        split[1] = Narrow(second + restPart);
    });
}

void Differential::ClampShares() {
    const float first = std::bit_cast<float>(ReadBits(split[0]));
    split[0] = Narrow(::nfs::math::Clamp_401d70(first, 0.0f, 1.0f));
    const float second = std::bit_cast<float>(ReadBits(split[1]));
    split[1] = Narrow(::nfs::math::Clamp_401d70(second, 0.0f, 1.0f));
}

void Differential::Calculate(DifferentialArgument& argument) {
    // Ordered <= rejects zero/negative factors, while NaN takes the adaptive
    // path, just as native TEST AH,41/JNP at68EFD3 does.
    if (traction[0] == 0 || traction[1] == 0 || argument.locked != 0 ||
        factor <= Zero()) {
        PublishFixed();
        return;
    }
    const DifferentialDemand demand = MeasureDemand(argument);
    PublishDemand(demand, argument);
    ClampShares();
}

#if defined(__i386__)
namespace {
__attribute__((noinline, noipa))
void BorrowDifferential(Differential* self, DifferentialArgument* argument) {
    self->Calculate(*argument);
}
}

// Native68EFA0's original locked word becomes the rounded remainder slot.
__attribute__((naked, noipa))
void NFS_THISCALL Differential::CalculateEntry(void*, unsigned char) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4"
                 : : "i"(&BorrowDifferential) : "memory");
}
#else
void Differential::CalculateEntry(void* self, unsigned char locked) {
    DifferentialArgument argument{};
    argument.locked = locked;
    static_cast<Differential*>(self)->Calculate(argument);
}
#endif
}  // namespace nfs::car::drive_torque

#if defined(__i386__)
NFS_BIND_CODE(0x0068efa0, nfs::car::drive_torque::Differential::CalculateEntry);
NFS_DIAGNOSTIC_CODE(0x0068efa0, nfs::car::drive_torque::Differential::CalculateEntry);
#endif
