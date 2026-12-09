#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"

namespace nfs::audio {

// Dispatch kind 0x54: an A8 word decoder with a saved loop-start state.
struct __attribute__((may_alias)) LoopingWordStreamState {
    std::uintptr_t pullEntry;
    std::uintptr_t releaseEntry;
    unsigned unk_08[5];
    void* decoder;
    unsigned position;
    unsigned loopStart;
    unsigned loopEnd;
    std::uintptr_t multiData;
    int channels;
    std::uintptr_t encodedData;
    unsigned samples;
    unsigned savedState;
    unsigned preludeAttached;
    unsigned encodedLoopStart;
    unsigned encodedLoopEnd;
    unsigned savedPair[2];
};
#if defined(__i386__)
static_assert(offsetof(LoopingWordStreamState, decoder) == 0x1c);
static_assert(offsetof(LoopingWordStreamState, position) == 0x20);
static_assert(offsetof(LoopingWordStreamState, channels) == 0x30);
static_assert(offsetof(LoopingWordStreamState, savedPair) == 0x4c);
static_assert(sizeof(LoopingWordStreamState) == 0x54);
#endif

class LoopingWordStreamHandler final {
public:
    static unsigned Setup(LoopingWordStreamState* state, unsigned char* description);
    static int Pull(LoopingWordStreamState* state, int wanted, unsigned unused, unsigned* output);
    static unsigned Position(LoopingWordStreamState* state);
    static void* Release(LoopingWordStreamState* state);
private:
    static unsigned SetupIncoming(volatile unsigned* incoming);
    static int PullIncoming(volatile unsigned* incoming);
    static int PullChannels(LoopingWordStreamState* state, volatile unsigned* incoming);
    static int PullLoop(LoopingWordStreamState* state, volatile unsigned* incoming);
    static void AttachPrelude(LoopingWordStreamState* state);
    static int RestartLoop(LoopingWordStreamState* state);
};
} // namespace nfs::audio
