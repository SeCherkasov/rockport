#include "game/math/legacy/racer_tyre_response.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstdint>
#include <cstring>
namespace nfs::math {
#if defined(__x86_64__)
// Mutable native storage for the original shared zero-degree sample slice.
float tireLateralZeroDegreeSamples[6] __asm__("tire_lateral_zero_degree_samples") = {};
#else
extern float tireLateralZeroDegreeSamples[6] __asm__("tire_lateral_zero_degree_samples");
#endif
namespace {
template <class T> T Read(const void* p, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(p) + offset, sizeof value);
    return value;
}
template <class T> void Write(void* p, unsigned offset, T value) {
    std::memcpy(static_cast<unsigned char*>(p) + offset, &value, sizeof value);
}
template <class Real> float Narrow(Real value) {
    volatile float slot = value;
    return slot;
}
// Each row is sampled at six evenly spaced points. The zero-degree row
// still refers to its original slice of the shared physics storage.
constinit float lateralForceSamples[6][6] = {
    {0.0f, 0x1.333334p0f, 0x1.266666p1f, 0x1.8p1f, 0x1.8p1f, 0x1.666666p1f},
    {0.0f, 0x1.b33334p0f, 0x1.99999ap1f, 0x1.133334p2f, 0x1.466666p2f, 0x1.4cccccp2f},
    {0.0f, 0x1.ccccccp0f, 0x1.cp1f, 0x1.39999ap2f, 0x1.733334p2f, 0x1.866666p2f},
    {0.0f, 0x1.d47ae2p0f, 0x1.ccccccp1f, 0x1.4p2f, 0x1.7d70a4p2f, 0x1.99999ap2f},
    {0.0f, 0x1.dc28f6p0f, 0x1.d9999ap1f, 0x1.466666p2f, 0x1.8851ecp2f, 0x1.acccccp2f},
    {0.0f, 0x1.e66666p0f, 0x1.e66666p1f, 0x1.4cccccp2f, 0x1.933334p2f, 0x1.c66666p2f},
};
constinit SampleTable lateralForceCurves[] = {
    {6, 0.0f, 10.0f, 0.5f, tireLateralZeroDegreeSamples}, {6, 0.0f, 10.0f, 0.5f, lateralForceSamples[0]},
    {6, 0.0f, 10.0f, 0.5f, lateralForceSamples[1]},       {6, 0.0f, 10.0f, 0.5f, lateralForceSamples[2]},
    {6, 0.0f, 10.0f, 0.5f, lateralForceSamples[3]},       {6, 0.0f, 10.0f, 0.5f, lateralForceSamples[4]},
    {6, 0.0f, 10.0f, 0.5f, lateralForceSamples[5]},
};
static_assert(sizeof(lateralForceCurves) / sizeof(SampleTable) == 7);

} // namespace
const SampleTable* RacerTyreLateralCurves() { return lateralForceCurves; }
// 68E090: the game supplies an absolute binary angle scaled by 2^-16.
Calculation RacerTyreLateralForce(void* wheel, const RacerTyreContext& context, float along, float turn) {
    return WithPrecision([&]<class Real>() -> Calculation {
        const Real exact = (Real(turn) * Real(360)) * Real(.5f);
        const float degrees = Narrow(exact);
        const int index = IntegerConversion::ToInt32(exact);
        const float place = Narrow((Real(along) * Real(.001f)) * Real(.8f));
        Real answer;
        if (index >= 6) {
            const int slot = *context.index;
            const float weight = Read<float>(context.tyreRows, 0x18 + unsigned(slot) * 4);
            answer = Real(context.lateralCurves[6].Sample(place));
            answer *= Real(*context.lateralMultiplier);
            answer *= Real(Read<float>(wheel, 0x128));
            answer *= Real(weight);
            answer *= Real(2500);
            return answer;
        }
        const float first = Narrow(context.lateralCurves[index].Sample(place));
        const Real second = Real(context.lateralCurves[index + 1].Sample(place));
        const Real fraction = Real(degrees) - Real(index);
        answer = (second - Real(first)) * fraction + Real(first);
        const int slot = *context.index;
        answer *= Real(Read<float>(context.tyreRows, 0x18 + unsigned(slot) * 4));
        answer *= Real(*context.lateralMultiplier);
        answer *= Real(Read<float>(wheel, 0x128));
        answer *= Real(2500);
        return answer;
    });
}
// 68E180: compare the unrounded scale with one, then clamp its F32 copy.
float RacerTyreGate(const void* wheel, float value) {
    if (Read<unsigned char>(wheel, 0x134))
        return 1;
    if (Read<float>(wheel, 0xd0) < 0)
        return 1;
    if (Read<int>(wheel, 0xf8) < 2)
        return 1;
    return WithPrecision([&]<class Real>() {
        const Real scaled =
            (Real(value) - Real(std::bit_cast<float>(0x4156930cu))) * Real(std::bit_cast<float>(0x3de51141u));
        float selected = Narrow(scaled);
        if (!(scaled < Real(1)))
            selected = 1;
        else if (Real(0) > Real(selected))
            selected = 0;
        return Narrow(Real(selected) * Real(std::bit_cast<float>(0x3e199998u)) + Real(.85f));
    });
}
// 68E220: these are scalar wheel offsets; all pointer-bearing spec rows live
// in the explicit context and retain their original volatile read boundaries.
void UpdateRacerTyreLock(void* wheel, const RacerTyreContext& context, float step) {
    WithPrecision([&]<class Real>() {
        const int index = *context.index;
        const Real drive = ((Real(Read<float>(context.driveRows, 8 + unsigned(index) * 4)) * Real(1.3558f)) *
                            Real(Read<float>(context.driveRows, unsigned(index) * 4))) *
                           Real(*context.driveScale) * Real(Read<float>(wheel, 0xc8));
        const Real brake =
            ((Real(Read<float>(context.driveRows, 0x10)) * Real(1.3558f)) * Real(*context.brakeScale)) *
            Real(Read<float>(wheel, 0xcc));
        const Real rate = (drive + brake) * Real(*context.lockTorqueScale);
        const Real radius = Real(Read<float>(wheel, 0xc4));
        Real carried = Real(Read<float>(wheel, 0xd0));
        if (carried < Real(0))
            carried = -carried;
        const Real spent = Real(*context.lockSpeedScale) * carried + radius * Real(step);
        if (!(rate > spent)) {
            Write(wheel, 0x134, static_cast<unsigned char>(0));
            return;
        }
        Write(wheel, 0x134, static_cast<unsigned char>(rate > Real(1)));
        Write(wheel, 0xd0, 0u);
    });
}
// 68E2E0: strict sign tests differ for the two previous motion directions.
void SettleRacerTyre(void* wheel) {
    const int direction = Read<int>(wheel, 0x138);
    if (direction == 0) {
        if (Read<float>(wheel, 0xd0) < 0)
            Write(wheel, 0xd0, 0u);
    } else if (direction == 2) {
        if (Read<float>(wheel, 0xd0) > 0)
            Write(wheel, 0xd0, 0u);
    }
    const float value = Read<float>(wheel, 0xd0);
    const float epsilon = std::bit_cast<float>(0x358637bdu);
    if (value > epsilon) {
        Write(wheel, 0x138, 0);
        return;
    }
    if (value < -epsilon) {
        Write(wheel, 0x138, 2);
        return;
    }
    Write(wheel, 0x138, 1);
}
} // namespace nfs::math
