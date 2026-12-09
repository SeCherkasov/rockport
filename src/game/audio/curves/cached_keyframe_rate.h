#pragma once

namespace nfs::audio {
struct KeyframeRatePair { float value, position; };
struct CachedKeyframeRate {
    unsigned char index;
    float value, rate, reference;
    const KeyframeRatePair* keyframes;
};
// The output rate is stored twice; updateRate is read after the first store.
void RecomputeCachedKeyframeRate(CachedKeyframeRate& state, const volatile float& updateRate);
}
