#include "game/car/powertrain/engineracer.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
// The original caller's word stays live across both control callbacks.
struct __attribute__((may_alias)) RacerTimerArguments {
    volatile float step;
};
static_assert(sizeof(RacerTimerArguments) == 4);

namespace {
const volatile float& TimerConstant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
}  // namespace

void EngineRacer::RunTimerShiftDecision() {
    RacerControlSource* const source = controlSource;
    if (source != nullptr && source->CanDecideShift() != 0) {
        DecideShift();
    }
}

void EngineRacer::AdvanceShiftTimer(RacerTimerArguments& actual) {
    long double current = shiftTimer;
    asm volatile("" : "+t"(current) :: "memory");
    if (!(current > TimerConstant(NFS_AT_INT(sharedFloatZero)))) return;

    // Native publishes F32 with FST, then compares the same wide difference.
    long double left;
    asm volatile("flds %2; fsubs %3; fsts %1"
        : "=&t"(left), "=m"(shiftTimer)
        : "m"(shiftTimer), "m"(actual.step) : "memory");
    if (left <= TimerConstant(NFS_AT_INT(sharedFloatZero))) {
        shiftTimer = 0.0f;
    }
}

void EngineRacer::AdvanceSportShiftHold(RacerTimerArguments& actual) {
    long double current = sportShiftHold;
    asm volatile("" : "+t"(current) :: "memory");
    if (!(current > TimerConstant(NFS_AT_INT(sharedFloatZero)))) return;
    if (shiftState == 0) return;

    RacerControlSource* const source = controlSource;
    if (source == nullptr) {
        sportShiftHold = 0.0f;
        return;
    }
    RacerControlRecord* const record = source->Record();
    long double drain = record->shiftTimerScale;
    asm volatile("" : "+t"(drain) :: "memory");
    drain = TimerConstant(NFS_AT_INT(rdata_008AAC9C)) - drain;
    asm volatile("" : "+t"(drain) :: "memory");
    drain *= actual.step;
    asm volatile("" : "+t"(drain) :: "memory");
    long double left = static_cast<long double>(sportShiftHold) - drain;
    asm volatile("" : "+t"(left) :: "memory");
    // Unlike the first timer, this boundary floors unordered results too.
    if (!(left > TimerConstant(NFS_AT_INT(sharedFloatZero)))) {
        left = TimerConstant(NFS_AT_INT(sharedFloatZero));
    }
    sportShiftHold = static_cast<float>(left);
}

void EngineRacer::UpdateShiftTimers(RacerTimerArguments& actual) {
    RunTimerShiftDecision();
    AdvanceShiftTimer(actual);
    AdvanceSportShiftHold(actual);
}

__attribute__((force_align_arg_pointer, noinline, used))
void RacerShiftTimersBorrowed(EngineRacer* self, RacerTimerArguments* actual) {
    self->UpdateShiftTimers(*actual);
}

__attribute__((naked, noipa))
void NFS_THISCALL EngineRacer::UpdateShiftTimersEntry(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&RacerShiftTimersBorrowed) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006af670, nfs::car::EngineRacer::UpdateShiftTimersEntry);
NFS_DIAGNOSTIC_CODE(0x006af670, nfs::car::EngineRacer::UpdateShiftTimersEntry);
