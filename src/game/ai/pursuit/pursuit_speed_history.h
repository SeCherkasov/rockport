#pragma once

#include <cstddef>
#include "game/math/calculation.h"
#include "core/original.h"

namespace nfs::ai {

// Embedded at AIActionPursuitOffRoad+0x60. Start_420240 initializes
// the sixteen samples, current value, carried time, and ring cursor.
struct __attribute__((may_alias)) PursuitSpeedHistory {
    unsigned unk_00;
    volatile unsigned samples[16];
    volatile unsigned currentValue;
    volatile unsigned carriedTime;
    volatile unsigned cursor;

    unsigned RecordDue(const volatile unsigned& actualValue,
                       const volatile unsigned& actualElapsed);
    math::Calculation SampleBack(const volatile unsigned& actualBack) const;

private:
    void RecordSample(unsigned step, math::Calculation inverseElapsed,
                      const volatile unsigned& actualValue);
    math::Calculation SampleRecent(const volatile unsigned& actualBack) const;
    math::Calculation SampleInterval(unsigned intervals, unsigned newest,
                               const volatile unsigned& actualBack) const;
};
static_assert(sizeof(PursuitSpeedHistory) == 0x50);
static_assert(offsetof(PursuitSpeedHistory, samples) == 4);
static_assert(offsetof(PursuitSpeedHistory, currentValue) == 0x44);
static_assert(offsetof(PursuitSpeedHistory, carriedTime) == 0x48);
static_assert(offsetof(PursuitSpeedHistory, cursor) == 0x4c);

// Raw binary32 packets: no argument is passed through an FP load/store.
// The entries borrow the caller's original cells until the operation ends.
unsigned NFS_THISCALL PursuitHistoryRecordEntry(PursuitSpeedHistory*, unsigned, unsigned);
math::Calculation NFS_THISCALL PursuitHistorySampleEntry(const PursuitSpeedHistory*, unsigned);

}  // namespace nfs::ai
