#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/powertrain/engineracer.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Zero() { return Constant(NFS_AT(sharedFloatZero)); }
long double AxleVelocity(RacerWheelSet* held, int first, int second) {
    const volatile float stored = held->table->angularVelocity(held, first);
    const long double other = held->table->angularVelocity(held, second);
    return other + stored;
}
__attribute__((noinline, noipa, force_align_arg_pointer))
long double BorrowDifferential(EngineRacer* engine,
                             const volatile unsigned char* clamped) {
    return engine->DifferentialAngularVelocity(*clamped);
}
}  // namespace

long double EngineRacer::DifferentialAngularVelocity(
        const volatile unsigned char& clamped) {
    const bool floored = gearbox.Current() == 0;
    volatile float front = 0.0f;
    if (transmissionRecord->frontLoad > Zero()) {
        RacerWheelSet* const held = wheelSet;
        const long double pair = AxleVelocity(held, 1, 0);
        const unsigned char clampFront = clamped;
        const long double sum = pair * Constant(NFS_AT(sharedGeneralHalf));
        if (clampFront != 0) {
            front = floored ? (sum < Zero() ? sum : Zero())
                            : (sum > Zero() ? sum : Zero());
        } else {
            const long double reach = sum < Zero() ? -sum : sum;
            if (reach > Zero()) front = sum;
        }
    }
    if (transmissionRecord->frontLoad < Constant(NFS_AT(sharedUnitAndBaseInterface))) {
        RacerWheelSet* const held = wheelSet;
        const long double pair = AxleVelocity(held, 3, 2);
        const unsigned char clampRear = clamped;
        const long double rear = pair * Constant(NFS_AT(sharedGeneralHalf));
        if (clampRear != 0) {
            if (floored) return rear < front ? rear : front;
            return rear > front ? rear : front;
        }
        const long double behind = rear < Zero() ? -rear : rear;
        const long double ahead = front < Zero() ? -front : front;
        return behind > ahead ? rear : front;
    }
    return front;
}

__attribute__((naked, noipa))
long double NFS_THISCALL EngineRacer::DifferentialAngularVelocityEntry(
        EngineRacer*, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" : : "i"(&BorrowDifferential) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00692140, nfs::car::EngineRacer::DifferentialAngularVelocityEntry);
NFS_DIAGNOSTIC_CODE(0x00692140, nfs::car::EngineRacer::DifferentialAngularVelocityEntry);
