#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {
// These handlers borrow sample storage; the looped end is inclusive, while
// the one-shot end is exclusive. The first seven words belong to dispatch.
struct __attribute__((may_alias)) SampleBufferStreamState {
    unsigned pullEntry;
    unsigned unk_04[6];
    unsigned samples;
    unsigned position;
    unsigned end;
    unsigned wide;
};
struct __attribute__((may_alias)) LoopedSampleBufferStreamState {
    unsigned pullEntry;
    unsigned unk_04[6];
    unsigned samples;
    unsigned position;
    unsigned loopStart;
    unsigned loopEnd;
    unsigned wide;
};
static_assert(offsetof(SampleBufferStreamState, samples) == 0x1c);
static_assert(offsetof(SampleBufferStreamState, position) == 0x20);
static_assert(sizeof(SampleBufferStreamState) == 0x2c);
static_assert(offsetof(LoopedSampleBufferStreamState, loopEnd) == 0x28);
static_assert(sizeof(LoopedSampleBufferStreamState) == 0x30);

class SampleBufferStreamHandler final {
public:
    static void* SetupOnce(SampleBufferStreamState*, void* parameters);
    static void* SetupLooped(LoopedSampleBufferStreamState*, void* parameters);
    static unsigned Position(void* state);
    static unsigned LoopedPosition(void* state);
    static int PullOnce(SampleBufferStreamState*, int wanted, unsigned unused, float* output);
    static int PullLooped(LoopedSampleBufferStreamState*, int wanted, unsigned unused, float* output);
private:
    static int PullOnceIncoming(volatile unsigned* input);
    static int PullLoopedIncoming(volatile unsigned* input);
    static void Widen(unsigned wide, unsigned samples, unsigned position,
                      unsigned count, unsigned output);
};
} // namespace nfs::audio
