#if defined(__i386__)
#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/powertrain/automatic_gear_selection.h"
#include "game/car/powertrain/enginespline.h"
#include "game/car/powertrain/enginetraffic.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::car {
namespace {

// NFS_OBJ resolves its typed live-data address through this existing helper.
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

long double SplineRatio(EngineSpline& engine, int gear) {
    return EngineSpline::GearRatioEntry(&engine, gear);
}
long double TrafficRatio(EngineTraffic& engine, int gear) {
    return EngineTraffic::GearRatioEntry(&engine, gear);
}
int NextGear(int gear, unsigned increment) {
    return std::bit_cast<int>(static_cast<unsigned>(gear) + increment);
}

struct ShiftWindow {
    volatile float rpm;
    volatile float up;
    volatile float down;
    volatile float lower;
    volatile float lowRatio;
};

// Thresholds, ratios and the computed lower boundary have separate native
// F32 stores. The second ratio remains wide during division/multiplication.
template<class Engine, class Ratio>
void GatherWindow(Engine& engine, int initialGear, ShiftWindow& window,
                  Ratio ratio) {
    auto& schedule = engine.ShiftSchedule();
    window.up = schedule.Upshift(initialGear);
    window.down = schedule.Downshift(initialGear);
    window.lower = 0.0f;
    window.lowRatio = ratio(engine, NextGear(initialGear, ~0u));
    const int current = engine.selectedGear;
    if (current != 2 && window.lowRatio > NFS_OBJ(sharedFloatZero)) {
        volatile float previous = schedule.PreviousUpshift(current);
        const long double highRatio = ratio(engine, current);
        window.lower = highRatio *
            (static_cast<long double>(previous) / window.lowRatio) -
            NFS_OBJ(sharedNumeric200);
    }
}

template<class Engine>
int AdjustLowGearWindow(Engine& engine, ShiftWindow& window) {
    const int gear = engine.selectedGear;
    if (gear <= 2) {
        if (engine.ShiftSchedule().throttle < NFS_OBJ(sharedFloat0p2)) {
            window.down = static_cast<long double>(
                engine.automaticEngineRecord->idleRpm) +
                NFS_OBJ(rdata_008AAC40, .field_00);
        } else {
            window.down = 0.0f;
        }
    }
    return gear;
}

bool AllWheelsReady(EngineSpline& engine) {
    unsigned all = 1;
    // Every wheel is visited even after a failure; callbacks can replace the
    // wheel interface. A successful contact requires a fresh receiver for slip.
    for (int wheel = 0; wheel < 4; ++wheel) {
        AutomaticShiftWheels* const contact = engine.shiftWheels;
        unsigned ready = 0;
        if (contact->Touching(wheel) != 0) {
            AutomaticShiftWheels* const slip = engine.shiftWheels;
            if (slip->Slip(wheel) < NFS_OBJ(earlySharedFloatFour, .four)) {
                ready = 1;
            }
        }
        all &= ready;
    }
    return all != 0;
}

void SelectLowerGear(AutomaticTransmission& transmission, int heldGear,
                     const ShiftWindow& window) {
    if (!(window.rpm <= window.down) || heldGear <= 1 ||
        !(window.rpm <= window.lower)) {
        return;
    }
    transmission.Select(NextGear(heldGear, ~0u));
}

// The borrowed incoming word is read only after AutoShift and its callbacks.
__attribute__((noinline, noipa))
void BorrowTrafficShift(EngineTraffic* engine, volatile unsigned* originalStep) {
    engine->AdvanceShifting(*originalStep);
}

}  // namespace

// 6A1740: selection for the spline engine additionally requires all wheels.
void EngineSpline::AutoShift() {
    const int initialGear = selectedGear;
    if (initialGear == 0 || shiftHold > NFS_OBJ(sharedFloatZero)) return;
    ShiftWindow window;
    window.rpm = static_cast<long double>(ShiftSchedule().angularVelocity) *
                 NFS_OBJ(rdata_008A9394);
    if (initialGear == 1) {
        selectedGear = 2;
        return;
    }
    if (!(shiftHold <= NFS_OBJ(sharedFloatZero))) return;
    GatherWindow(*this, initialGear, window, SplineRatio);
    int heldGear = AdjustLowGearWindow(*this, window);
    if (window.rpm >= window.up) {
        AutomaticTransmissionTable* const heldTable = transmission.table;
        heldGear = selectedGear;
        if (heldGear < heldTable->count(&transmission)) {
            if (AllWheelsReady(*this)) {
                const int next = NextGear(selectedGear, 1u);
                transmission.Select(next);
            }
            return;
        }
    }
    SelectLowerGear(transmission, heldGear, window);
}
void NFS_THISCALL EngineSpline::AutoShiftEntry(void* self) {
    static_cast<EngineSpline*>(self)->AutoShift();
}

// 6A3180: traffic selects from the held gear across Count's callback.
void EngineTraffic::AutoShift() {
    const int initialGear = selectedGear;
    if (initialGear == 0 || shiftHold > NFS_OBJ(sharedFloatZero)) return;
    ShiftWindow window;
    window.rpm = static_cast<long double>(ShiftSchedule().angularVelocity) *
                 NFS_OBJ(rdata_008A9394);
    if (initialGear == 1) {
        selectedGear = 2;
        return;
    }
    if (!(shiftHold <= NFS_OBJ(sharedFloatZero))) return;
    GatherWindow(*this, initialGear, window, TrafficRatio);
    int heldGear = AdjustLowGearWindow(*this, window);
    if (window.rpm >= window.up) {
        AutomaticTransmissionTable* const heldTable = transmission.table;
        heldGear = selectedGear;
        if (heldGear < heldTable->count(&transmission)) {
            transmission.Select(NextGear(heldGear, 1u));
            return;
        }
    }
    SelectLowerGear(transmission, heldGear, window);
}
void NFS_THISCALL EngineTraffic::AutoShiftEntry(void* self) {
    static_cast<EngineTraffic*>(self)->AutoShift();
}

// 6A3440: publish F32 timer, compare the still-wide difference, keep NaN.
void EngineTraffic::AdvanceShifting(volatile unsigned& originalStep) {
    if (selectedGear >= 1) AutoShift();
    if (!(shiftHold > NFS_OBJ(sharedFloatZero))) return;
    const float heldTimer = shiftHold;
    const float step = std::bit_cast<float>(static_cast<unsigned>(originalStep));
    const long double remaining = static_cast<long double>(heldTimer) - step;
    shiftHold = static_cast<float>(remaining);
    if (remaining <= NFS_OBJ(sharedFloatZero)) shiftHold = 0.0f;
}

// Preserve the physical first formal through callbacks; no extra data copy.
__attribute__((naked, noipa))
void NFS_THISCALL EngineTraffic::AdvanceShiftingEntry(void*, unsigned) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : "i"(&BorrowTrafficShift) : "memory");
}

}  // namespace nfs::car
NFS_BIND_CODE(0x006a1740, nfs::car::EngineSpline::AutoShiftEntry);
NFS_DIAGNOSTIC_CODE(0x006a1740, nfs::car::EngineSpline::AutoShiftEntry);
NFS_BIND_CODE(0x006a3180, nfs::car::EngineTraffic::AutoShiftEntry);
NFS_DIAGNOSTIC_CODE(0x006a3180, nfs::car::EngineTraffic::AutoShiftEntry);
NFS_BIND_CODE(0x006a3440, nfs::car::EngineTraffic::AdvanceShiftingEntry);
NFS_DIAGNOSTIC_CODE(0x006a3440, nfs::car::EngineTraffic::AdvanceShiftingEntry);

#endif
