#pragma once
#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#endif

#include <cstddef>

namespace nfs::audio {

struct __attribute__((may_alias)) OnePoleFilterMemory {
    float previous;
    float feedbackGain;
    float inputGain;
};

// The stream graph and channel scalers share this 0x28-byte stage. Coefficient
// setup remains owned by the existing ratio/complement operation at 824F3A.
struct __attribute__((may_alias)) OnePoleFilterState {
#if defined(__x86_64__)
    NativeSignalPull pullEntry;
    NativeSignalRelease releaseEntry;
#else
    unsigned pullEntry;
    unsigned releaseEntry;
#endif
    void* source;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned unk_14;
    unsigned short size;
    unsigned char sourceFlag;
    unsigned char active;
    OnePoleFilterMemory filter;
};
#if !defined(__x86_64__)
static_assert(sizeof(OnePoleFilterMemory) == 12);
#endif
#if !defined(__x86_64__)
static_assert(sizeof(OnePoleFilterState) == 0x28);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(OnePoleFilterState, source) == 8);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(OnePoleFilterState, sourceFlag) == 0x1a);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(OnePoleFilterState, filter) == 0x1c);
#endif

class OnePoleFilterStage {
public:
    static int Initialize(OnePoleFilterState* state);
    static int Pull(OnePoleFilterState* state, int count,
                    const float* input, float* output);
    static void Process(OnePoleFilterMemory* state, int count,
                        const float* input, float* output);

private:
    static int PullIncoming(volatile unsigned* incoming);
};

} // namespace nfs::audio
