#pragma once

namespace nfs::audio {

#if defined(__x86_64__)
struct GainCurveScratch {
    int last = -1;
    int negativeWhole = 0;
    int negativeRemainder = 0;
};
GainCurveScratch& NativeGainCurveScratch();
#endif
int Lookup_4e4120(int value);
int SampleGainCurve(unsigned shape, int x, unsigned char decibels);
int LookupPatternDecibels(unsigned pattern);

}  // namespace nfs::audio
