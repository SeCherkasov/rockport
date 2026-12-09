#include "game/car/powertrain/enginedragster.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) HeatWord { volatile unsigned bits; };
float Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
float One() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
}
float Rate(bool rising) {
    const unsigned address = rising ? NFS_AT(rdata_00899D6C) : NFS_AT(rdata_008AAE40);
    return *reinterpret_cast<const volatile float*>(address);
}
__attribute__((noinline, noipa))
void BorrowDragsterHeat(EngineDragster* engine, volatile unsigned* step) {
    engine->ComputeHeat(*step);
}
}

bool EngineDragster::HeatUpdateAllowed() {
    DragsterHeatControl* const firstControl = heatControl;
    if (firstControl->Limited() != 0) {
        return false;
    }
    // Native693103 reloads the control after its first callback.
    DragsterHeatControl* const secondControl = heatControl;
    if (secondControl->Mode() != 0) {
        return false;
    }
    DragsterHeatDriver* const driver = heatDriver;
    DragsterHeatSubject* const subject = driver->Subject();
    if (subject != nullptr && subject->Blocked() != 0) {
        return false;
    }
    if (heatGate.Blocked() != 0) {
        return false;
    }
    return gearbox.Current() != 2 || !(bonusStrength > Zero());
}

void EngineDragster::ComputeHeat(volatile unsigned& originalStep) {
    if (!HeatUpdateAllowed()) {
        return;
    }
    const float rate = Rate(normalizedRpm > Zero());
    // The actual incoming step is not captured until after every gate.
    const float step = std::bit_cast<float>(static_cast<unsigned>(originalStep));
    long double reached = static_cast<long double>(rate) * step + torquePenalty;
    if (Zero() > reached) {
        reached = Zero();
    }
    torquePenalty = reached;
    // Native6931A5 publishes F32 before comparing its still-wide ST0 value.
    asm volatile("" : "+t"(reached) : : "memory");
    if (reached >= One() && heatGate.Pin() != 0) {
        reinterpret_cast<volatile HeatWord*>(&torquePenalty)->bits = 0x3f800000u;
    }
}

__attribute__((naked, noipa))
void NFS_THISCALL EngineDragster::ComputeHeatEntry(void*, float) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4" : : "i"(&BorrowDragsterHeat) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006930f0, nfs::car::EngineDragster::ComputeHeatEntry);
NFS_DIAGNOSTIC_CODE(0x006930f0, nfs::car::EngineDragster::ComputeHeatEntry);
