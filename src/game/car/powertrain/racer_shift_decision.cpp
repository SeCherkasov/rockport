#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/powertrain/engineracer.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
const volatile float& ShiftDecisionConstant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
}  // namespace

// 0x006AF490: the decision has no incoming stack words or unwind credits.
// Timers only block ordered-positive values; unordered values continue.
bool EngineRacer::ShiftDecisionBlocked() {
    if (selectedGear == 0 ||
        shiftTimer > ShiftDecisionConstant(NFS_AT_INT(sharedFloatZero))) {
        return true;
    }
    RacerSimulationOwner* const owner = simulationOwner;
    if (owner->Blocked() != 0) {
        return true;
    }
    return sportShiftHold > ShiftDecisionConstant(NFS_AT_INT(sharedFloatZero));
}

void EngineRacer::SelectDownshift(int heldGear) {
    int target = static_cast<int>(static_cast<unsigned>(heldGear) - 1u);
    if (target > 2) {
        // Native 6AF52C publishes this F32 before the ratio callback. Each
        // returned ratio stays wide until the speed's separate F32 store.
        volatile float rpm = static_cast<float>(
            static_cast<long double>(wheelAngularVelocity) *
            ShiftDecisionConstant(NFS_AT_INT(rdata_008A9394)));
        __asm__ volatile("" : : "m"(rpm) : "memory");
        volatile float speed = static_cast<float>(
            RatioChangeEntry(this, target, heldGear) * rpm);
        while (ShiftPotentialEntry(this, target, speed) == 1) {
            const int current = selectedGear;
            --target;
            speed = static_cast<float>(
                RatioChangeEntry(this, target, current) * rpm);
            if (target <= 2) {
                break;
            }
        }
    }
    CommitGearEntry(this, target, 1);
}

void EngineRacer::SelectGroundedUpshift() {
    unsigned all = 1;
    // All four native wheel callbacks run, even after an earlier failure.
    for (int wheel = 0; wheel < 4; ++wheel) {
        RacerWheelSet* const wheels = wheelSet;
        unsigned below = 0;
        if (wheels->Grounded(wheel) != 0) {
            RacerWheelSet* const current = wheelSet;
            if (current->Load(wheel) <
                ShiftDecisionConstant(NFS_AT_INT(earlySharedFloatFour))) {
                below = 1;
            }
        }
        all &= below;
    }
    if (all != 0) {
        const int next =
            static_cast<int>(static_cast<unsigned>(selectedGear) + 1u);
        CommitGearEntry(this, next, 1);
    }
}

void EngineRacer::DecideShift() {
    if (ShiftDecisionBlocked()) {
        return;
    }
    const int gear = selectedGear;
    if (gear == 1) {
        selectedGear = 2;
        return;
    }
    switch (shiftState) {
    case 1:
        SelectDownshift(gear);
        return;
    case 2:
    case 4:
    case 5:
        SelectGroundedUpshift();
        return;
    default:
        return;
    }
}

void NFS_THISCALL EngineRacer::DecideShiftEntry(void* self) {
    static_cast<EngineRacer*>(self)->DecideShift();
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006af490, nfs::car::EngineRacer::DecideShiftEntry);
NFS_DIAGNOSTIC_CODE(0x006af490, nfs::car::EngineRacer::DecideShiftEntry);
