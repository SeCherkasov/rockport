#pragma once
#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#endif

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) DualCutoffFilterMemory {
    float history[8];
    float taps[5];
    float firstCutoff;
    float secondCutoff;
};
struct __attribute__((may_alias)) DualCutoffFilterState {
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
    unsigned short unk_18;
    unsigned char sourceFlag;
    unsigned char active;
    DualCutoffFilterMemory filter;
};
#if !defined(__x86_64__)
static_assert(sizeof(DualCutoffFilterState) == 0x58);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(DualCutoffFilterState, filter) == 0x1c);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(DualCutoffFilterMemory, firstCutoff) == 0x34);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(DualCutoffFilterMemory, secondCutoff) == 0x38);
#endif

class DualCutoffFilterStage {
public:
    static int Initialize(DualCutoffFilterState*);
    static void Configure(DualCutoffFilterState*, const int* fixedPoint);
    static int Pull(DualCutoffFilterState*, int, const float*, float*);
private:
    static void ConfigureIncoming(volatile unsigned*);
    static int PullIncoming(volatile unsigned*);
};
} // namespace nfs::audio
