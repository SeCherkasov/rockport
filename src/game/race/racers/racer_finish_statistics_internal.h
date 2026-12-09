#pragma once

#include "game/race/racers/racer_info.h"
#include "game/race/status/race_status.h"

namespace nfs::race::detail {
using FinishWord = unsigned __attribute__((may_alias));
inline unsigned FinishBits(const volatile float& value) {
    return *reinterpret_cast<const volatile FinishWord*>(&value);
}
inline void PublishFinishBits(volatile float& field, unsigned bits) {
    *reinterpret_cast<volatile FinishWord*>(&field) = bits;
}
inline float FinishFloat(unsigned bits) { return __builtin_bit_cast(float, bits); }

// The native frame carries raw F32 words between callbacks. Only its explicit
// FSTP32 publications round; arithmetic and the lap sum retain x87 width.
inline unsigned RoundFinishTime(long double value) {
    unsigned bits;
    __asm__ volatile("fstps %0" : "=m"(bits) : "t"(value) : "st");
    return bits;
}
// FILD occurs even when no charge is taken; retain that signed conversion
// before the difference/compare instead of allowing it to sink into the branch.
inline long double FinishCount(int count) {
    long double value;
    __asm__ volatile("fildl %1" : "=t"(value) : "m"(count) : "memory");
    return value;
}
inline unsigned short FinishCompare(long double value, float limit) {
    unsigned short status;
    __asm__ volatile("fldt %1\n\tfcomps %2\n\tfnstsw %%ax"
                     : "=a"(status) : "m"(value), "m"(limit) : "st");
    return status;
}
inline bool EmptyFinishCell(unsigned bits) {
    unsigned short status;
    // FUCOMPP (rather than FCOMP) is the native empty-cell test, including NaN.
    __asm__ volatile("flds %1\n\tfldz\n\tfucompp\n\tfnstsw %%ax"
                     : "=a"(status) : "m"(bits) : "st", "st(1)");
    return (status & 0x4500u) == 0x4000u;
}

struct FinishStatistics {
    unsigned elapsed;
    unsigned progress;
    unsigned projected;
};
RaceStatus* CurrentFinishRace();
void PublishLapStatistics(volatile RacerInfo& racer, const FinishStatistics& values,
                          int rows);
void PublishProgressStatistics(volatile RacerInfo& racer, const FinishStatistics& values);
}  // namespace nfs::race::detail
