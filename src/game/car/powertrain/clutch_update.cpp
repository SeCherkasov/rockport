#if defined(__x86_64__)
#include "game/car/powertrain/clutch.h"
#include "game/math/scalar/interval.h"
#include "core/hook.h"
#include <bit>
namespace nfs::car {
void Clutch::Advance(unsigned bits) {
    math::WithPrecision([&]<class Real>() {
        const Real left = Real(remainingTime.value) - std::bit_cast<float>(bits);
        remainingTime.value = static_cast<float>(left);
        if (left <= Real(0) && mode == 1u) mode = 0u;
    });
}
math::Calculation Clutch::Scale() const {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const unsigned heldMode = mode;
        if (heldMode == 1u) {
            const unsigned durationWord = duration.bits;
            const unsigned remainingWord = remainingTime.bits;
            const Real ramp = math::InverseLerp_401ae0(std::bit_cast<float>(remainingWord),
                0.0f, std::bit_cast<float>(durationWord));
            const Real weighted = ramp * Real(0.75f);
            return Real(1) - weighted;
        }
        return heldMode == 2u ? 0.25 : 1.0;
    });
}
math::Calculation Clutch::Update(unsigned bits) {
    if (remainingTime.value > 0.0f) Advance(bits);
    return Scale();
}
math::Calculation Clutch::UpdateEntry(void* self, unsigned bits) {
    return static_cast<Clutch*>(self)->Update(bits);
}
}
NFS_BIND_CODE(0x00691a10, nfs::car::Clutch::UpdateEntry);
NFS_DIAGNOSTIC_CODE(0x00691a10, nfs::car::Clutch::UpdateEntry);
#else
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/powertrain/clutch.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);
}

namespace nfs::car {
namespace {
long double Wide(float value) { return value; }
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
float Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
float One() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
}
float Quarter() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatQuarter));
}
float RampScale() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatThreeQuarters));
}
long double ReleaseRamp(unsigned remainingBits, unsigned durationBits) {
    // Native691A62 consumes physical ST0 in FMUL, without an F32 spill.
    long double answer;
    asm volatile("" : "=t"(answer)
                 : "0"(math::InverseLerp_401ae0(
                     std::bit_cast<float>(remainingBits), 0.0f,
                     std::bit_cast<float>(durationBits))) : "memory");
    return answer;
}
}

void Clutch::Advance(unsigned stepBits) {
    const long double heldRemaining = remainingTime.value;
    const long double left = heldRemaining - Wide(std::bit_cast<float>(stepBits));
    remainingTime.value = Narrow(left);
    // TEST AH,41/JP at691A35 bypasses both greater and unordered. Only
    // ordered <=0 may finish mode1, after the rounded timer publication.
    if (left <= Wide(Zero()) && mode == 1u) {
        mode = 0u;
    }
}

long double Clutch::Scale() const {
    const unsigned heldMode = mode;
    if (heldMode == 1u) {
        const unsigned durationBits = duration.bits;
        const unsigned remainingBits = remainingTime.bits;
        const long double ramp = ReleaseRamp(remainingBits, durationBits);
        const long double weighted = ramp * RampScale();
        return Wide(One()) - weighted;
    }
    if (heldMode == 2u) {
        return Quarter();
    }
    return One();
}

long double Clutch::Update(unsigned stepBits) {
    const long double heldRemaining = remainingTime.value;
    if (heldRemaining > Wide(Zero())) {
        Advance(stepBits);
    }
    return Scale();
}

long double NFS_THISCALL Clutch::UpdateEntry(void* self, unsigned stepBits) {
    // The native input is an unchanged raw F32 word; conversion is deferred
    // until the positive-timer arm actually consumes it.
    return static_cast<Clutch*>(self)->Update(stepBits);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00691a10, nfs::car::Clutch::UpdateEntry);
NFS_DIAGNOSTIC_CODE(0x00691a10, nfs::car::Clutch::UpdateEntry);

#endif
