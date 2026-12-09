#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/race/racers/racer_info.h"
#include "game/sim/clock.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
__attribute__((always_inline)) inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
__attribute__((always_inline)) inline void PublishSplit(volatile float& target,
                                                       long double value) {
    asm volatile("fstps %0" : "=m"(target) : "t"(value) : "st", "memory");
}

// FNSTSW supplies the low half of the native refusal reply. Keep the x87
// compare itself, including its unordered result and exception/status bits.
__attribute__((always_inline)) inline unsigned short ThresholdStatus(
        const volatile float& progress, const volatile float& threshold) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %0"
        : "=a"(status) : "m"(progress), "m"(threshold) : "st", "memory");
    return status;
}
__attribute__((always_inline)) inline unsigned short EmptyStatus(
        const volatile float& empty, const volatile float& stamp) {
    unsigned short status;
    asm volatile("flds %1\n\tflds %2\n\tfucompp\n\tfnstsw %0"
        : "=a"(status) : "m"(empty), "m"(stamp) : "st", "st(1)", "memory");
    return status;
}
} // namespace

unsigned RacerInfo::RecordProgressSplitCaptured(RacerInfo* self, unsigned incoming) {
    auto& racer = *static_cast<volatile RacerInfo*>(self);
    const unsigned thresholds[4] = {
        NFS_AT(sharedFloat20), NFS_AT(rdata_00891184),
        NFS_AT(sharedFloat60), NFS_AT(sharedFloat80)
    };
    unsigned reply = incoming;
    for (int slot = 3; slot >= 0; --slot) {
        const unsigned short threshold = ThresholdStatus(
            racer.distancePercent, Constant(thresholds[slot]));
        reply = (reply & 0xffff0000u) | threshold;
        if ((threshold & 0x0100u) != 0) continue;
        const unsigned short empty = EmptyStatus(
            Constant(NFS_AT(sharedFloatZero)), racer.progressTimes[slot]);
        reply = (reply & 0xffff0000u) | empty;
        // Native TEST AH,44 / JP rejects even parity, including unordered.
        if (__builtin_parity(static_cast<unsigned>(empty) & 0x4400u) == 0) continue;

        long double elapsed;
        if (racer.raceTimer.running != 0) {
            const long double now = sim::SimulationClock::ElapsedSeconds();
            elapsed = now;
            elapsed -= racer.raceTimer.startedAt;
            Ordered(elapsed);
            elapsed += racer.raceTimer.accumulated;
        } else {
            elapsed = racer.raceTimer.accumulated;
        }
        // Only the final publication rounds the running value to F32.
        PublishSplit(racer.progressTimes[slot], elapsed);
        const int position = racer.position;
        racer.progressPositions[slot] = position;
        return __builtin_bit_cast(unsigned, position);
    }
    return reply;
}

unsigned NFS_THISCALL RacerInfo::RecordProgressSplit(RacerInfo*) {
    asm volatile(
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&RacerInfo::RecordProgressSplitCaptured) : "memory");
}
} // namespace nfs::race

NFS_BIND_CODE(0x005e3400, nfs::race::RacerInfo::RecordProgressSplit);
NFS_DIAGNOSTIC_CODE(0x005e3400, nfs::race::RacerInfo::RecordProgressSplit);
