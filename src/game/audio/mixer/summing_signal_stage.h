#pragma once
#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#endif

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) SummingSignalState {
#if defined(__x86_64__)
    NativeSignalPull pullEntry;
    NativeSignalRelease releaseEntry;
#else
    unsigned pullEntry;
    unsigned releaseEntry;
#endif
    void* firstSource;
    void* secondSource;
    unsigned unk_10;
    unsigned unk_14;
    unsigned short unk_18;
    unsigned char sourceFlag;
    unsigned char active;
    float* scratch;
    int capacity;
};
#if !defined(__x86_64__)
static_assert(sizeof(SummingSignalState) == 0x24);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(SummingSignalState, scratch) == 0x1c);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(SummingSignalState, capacity) == 0x20);
#endif

class SummingSignalStage {
public:
    static int Initialize(SummingSignalState* state);
    static void* Release(SummingSignalState* state);
    static int Pull(SummingSignalState*, int, const float*, float*);
private:
    static int PullIncoming(volatile unsigned* incoming);
};
} // namespace nfs::audio
