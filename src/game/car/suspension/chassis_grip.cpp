#include "game/car/suspension/chassis_grip.h"
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/chassis.h"
#include "game/math/sampling/sample_table.h"
#include "game/math/scalar/interval.h"

namespace nfs::car {
namespace {
// Chassis response points shared with car-upgrade weights at 0x008F89A8.
constexpr float lateralGrip[] = {
    0.833f, 0.958f, 1.008f, 1.0167f, 1.033f, 1.033f, 1.033f, 1.0167f, 1.0f, 1.0f,
};
constexpr math::SampleTable lateralGripCurve{10, 0.0f, 1.0f, 9.0f, lateralGrip};

#if defined(__i386__)
struct TireHeatWheelTable {
    void* reserved00[2];
    unsigned NFS_THISCALL (*count)(void*);
    void* reserved0c[9];
    math::Calculation NFS_THISCALL (*heatSample)(void*, unsigned);
};

#else
using TireHeatWheelTable = ChassisNativeWheelTable;
#endif

TireHeatWheelTable& WheelTable(void* wheels) { return **static_cast<TireHeatWheelTable* volatile*>(wheels); }
} // namespace

math::Calculation MaximumChassisSlip(const ChassisState& state) {
    const float ramp = math::InverseLerp_401ae0(state.speed.value, 10.0f, 71.0f);
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real maximum = Real(ramp) + Real(0.5f);
        return state.optionalCode != 0 ? maximum : Real(71.0f);
    });
}

math::Calculation ChassisLateralGripScale(const ChassisState& state) {
    if (state.chassisCode == 1)
        return 3.0f;
    const float key = math::InverseLerp_401ae0(state.speed.value, 0.0f, 0x1.2ffafcp+5f);
    const auto grip = lateralGripCurve.Sample(key);
    return math::WithPrecision(
        [&]<class Real>() -> math::Calculation { return Real(grip) * Real(0x1.333334p+0f); });
}

void UpdateChassisTireHeat(void* wheels, volatile float& blend, const ChassisState& state) {
    if ((state.controlFlags & 1u) != 0) {
        for (unsigned index = 0; index < WheelTable(wheels).count(wheels); ++index) {
            if (!(WheelTable(wheels).heatSample(wheels, index) > 0.5f))
                continue;
            math::WithPrecision([&]<class Real>() {
                const Real step = Real(state.step.value) * Real(0x1.555556p-2f);
                const Real warmed = step + Real(blend);
                blend = warmed;
                blend = warmed < Real(1.0f) ? warmed : Real(1.0f);
            });
            return;
        }
    } else if (blend > 0.0f) {
        math::WithPrecision([&]<class Real>() {
            const Real step = Real(state.step.value) * Real(0x1.555556p-3f);
            const Real cooled = Real(blend) - step;
            blend = cooled;
            blend = cooled > Real(0.0f) ? cooled : Real(0.0f);
        });
    }
}

#if defined(__x86_64__)
math::Calculation NFS_STDCALL ComputeMaxSlip_68d420(void* state) {
    return MaximumChassisSlip(*static_cast<const ChassisState*>(state));
}
math::Calculation NFS_STDCALL ComputeLateralGripScale_68d5f0(void* state) {
    return ChassisLateralGripScale(*static_cast<const ChassisState*>(state));
}
void Chassis::UpdateTireHeat(const ChassisState& state) {
    UpdateChassisTireHeat(nativeWheelList, tireHeatBlend, state);
}
#endif
} // namespace nfs::car

#if defined(__x86_64__)
namespace nfs::sweep47 {
::nfs::math::Calculation NFS_STDCALL Chassis_ComputeTractionScale(void* pointer) {
    auto& state = *static_cast<const ::nfs::car::ChassisState*>(pointer);
    // 68D640 samples the ten binary32 upgrade weights at 8F8980.
    static constexpr float points[] = {0.909f, 1.045f, 1.09f, 1.09f, 1.09f, 1.09f, 1.09f, 1.045f, 1.0f, 1.0f};
    static constexpr ::nfs::math::SampleTable curve{10, 0.0f, 1.0f, 9.0f, points};
    ::nfs::math::Calculation scale;
    if (state.chassisCode == 1)
        scale = 1.1f;
    else {
        const float key = ::nfs::math::InverseLerp_401ae0(state.speed.value, 0.0f, 0x1.2ffafcp+5f);
        const auto sample = curve.Sample(key);
        scale = ::nfs::math::WithPrecision(
            [&]<class Real>() -> ::nfs::math::Calculation { return Real(sample) * Real(1.1f); });
    }
    return state.optionalCode != 0 ? scale : 2.0f;
}
} // namespace nfs::sweep47
#endif
