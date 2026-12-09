#pragma once
#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#endif

#include <cstddef>

namespace nfs::audio {

// The effect-node prefix accessed by the feedback delay operations. This is
// not a claim about the allocation size of every middleware effect node.
struct FeedbackDelayState {
#if defined(__x86_64__)
    NativeSignalPull feedEntry;
    NativeSignalRelease releaseEntry;
#else
    unsigned feedEntry;
    unsigned releaseEntry;
#endif
    void* source;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned unk_14;
    unsigned short unk_18;
    unsigned char sourceFlag;
    unsigned char active;
    float* samples;
    void* allocation;
    int position;
    int length;
    float feedbackGain;
    float outputGain;
};
#if !defined(__x86_64__)
static_assert(offsetof(FeedbackDelayState, sourceFlag) == 0x1a);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(FeedbackDelayState, samples) == 0x1c);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(FeedbackDelayState, allocation) == 0x20);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(FeedbackDelayState, position) == 0x24);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(FeedbackDelayState, feedbackGain) == 0x2c);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(FeedbackDelayState, outputGain) == 0x30);
#endif

class FeedbackDelayLine final {
public:
    static unsigned Construct(FeedbackDelayState* state);
    static void Configure(FeedbackDelayState* state, const unsigned* parameters);
    static void* Release(FeedbackDelayState* state);
    static int Feed(FeedbackDelayState* state, int count,
                    const float* input, float* output);
    static void Mix(FeedbackDelayState* state, int count,
                    const float* input, float* output);
private:
    static void ConfigureIncoming(volatile unsigned* incoming);
    static int FeedIncoming(volatile unsigned* incoming);
    static void MixIncoming(volatile unsigned* incoming);
};
} // namespace nfs::audio
