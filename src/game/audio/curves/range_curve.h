#pragma once

#include <cstddef>

namespace nfs::audio {
// A cached mapping between input and output ranges (0x004b0720).
struct __attribute__((may_alias)) RangeCurve {
    float outputStart;
    float outputEnd;
    float inputStart;
    float inputEnd;
    float input;
    float value;
    unsigned char dirty;
    unsigned char unk_19[3];

    void Recalculate();
    float Read();
    float Sample(unsigned inputWord);
    void SetInput(unsigned inputWord);
};
// 0x004ba510: construct the same interval used by scripted sound tracks.
void InitializeRangeCurve(RangeCurve&, float outputStart, float outputEnd,
                          float inputStart, float inputEnd);
static_assert(offsetof(RangeCurve, outputStart) == 0);
static_assert(offsetof(RangeCurve, outputEnd) == 4);
static_assert(offsetof(RangeCurve, inputStart) == 8);
static_assert(offsetof(RangeCurve, inputEnd) == 0xc);
static_assert(offsetof(RangeCurve, input) == 0x10);
static_assert(offsetof(RangeCurve, value) == 0x14);
static_assert(offsetof(RangeCurve, dirty) == 0x18);
}  // namespace nfs::audio
