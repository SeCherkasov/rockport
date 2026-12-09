#include "game/car/powertrain/enginedragster.h"
#include "game/car/powertrain/engineracer.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::car {
namespace {
float Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
float One() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
}
long double Wide(float value) { return value; }
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
float ReadStep(volatile unsigned& originalStep) {
    return std::bit_cast<float>(static_cast<unsigned>(originalStep));
}

__attribute__((noinline, noipa))
void BorrowDragsterSimulation(EngineDragster* engine, volatile unsigned* step) {
    engine->Simulate(*step);
}
}  // namespace

void EngineDragster::Simulate(volatile unsigned& originalStep) {
    // Native 6B00F6 holds the initial word across both nested calls. Neither
    // call receives the later scratch publications in the original argument.
    const unsigned heldStep = originalStep;
    shiftStrength.bits = 0u;
    Named<void NFS_THISCALL(void*, unsigned)>(
        &EngineRacer::SimulateEntry)(this, heldStep);
    // Native6B010C forwards the held raw F32 word. Match the accepted float
    // formal using bit_cast, without a numerical integer-to-float conversion.
    Named<void NFS_THISCALL(void*, float)>(
        &EngineDragster::ComputeHeatEntry)(this, std::bit_cast<float>(heldStep));
    AdvanceShiftBonus(originalStep);
    PublishRpmFraction(originalStep);
}

void EngineDragster::AdvanceShiftBonus(volatile unsigned& originalStep) {
    if (!(bonusStrength > Zero())) {
        return;
    }
    auto& coupling = *reinterpret_cast<RacerClutchCoupling*>(&gearbox);
    if (coupling.Coupled() != 0) {
        return;
    }
    // Native reloads S+4 after Coupled, publishes F32, then tests the still
    // wide subtraction. The barrier retains that publication/FP boundary.
    long double remaining = Wide(bonusDuration) - Wide(ReadStep(originalStep));
    bonusDuration = static_cast<float>(remaining);
    asm volatile("" : "+t"(remaining) : : "memory");
    if (remaining <= Wide(Zero())) {
        bonusDuration = 0.0f;
        bonusStrength = 0.0f;
    }
}

void EngineDragster::PublishRpmFraction(volatile unsigned& originalStep) {
    // The native first result replaces S+4 before the next callback. Later
    // callbacks can observe/change that same cell; do not cache its low bound.
    originalStep = std::bit_cast<unsigned>(Narrow(rpmTrack.Minimum()));
    const float high = Narrow(rpmTrack.Maximum());
    long double current = rpmTrack.Current();
    volatile float roundedCurrent = static_cast<float>(current);
    asm volatile("" : "+t"(current) : : "memory");
    if (!(current > Wide(ReadStep(originalStep)))) {
        normalizedRpm = 0.0f;
        return;
    }
    const long double span = Wide(high) - Wide(ReadStep(originalStep));
    if (!(span > Wide(Zero()))) {
        return;
    }
    const float fraction =
        Narrow((Wide(roundedCurrent) - Wide(ReadStep(originalStep))) / span);
    originalStep = std::bit_cast<unsigned>(fraction);
    if (!(ReadStep(originalStep) < One())) {
        normalizedRpm = One();
        return;
    }
    const float selected = ReadStep(originalStep);
    normalizedRpm = Wide(Zero()) > Wide(selected) ? Zero() : selected;
}

__attribute__((naked, noipa))
void NFS_THISCALL EngineDragster::SimulateEntry(void*, unsigned) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4" : : "i"(&BorrowDragsterSimulation) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b00f0, nfs::car::EngineDragster::SimulateEntry);
NFS_DIAGNOSTIC_CODE(0x006b00f0, nfs::car::EngineDragster::SimulateEntry);
