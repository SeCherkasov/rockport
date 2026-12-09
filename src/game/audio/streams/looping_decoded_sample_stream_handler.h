#pragma once

#include <cstddef>

namespace nfs::audio {

// The second codec-handler slot reserves 0x30 bytes. A prelude is followed
// by repeated decoding of the inclusive loop range from the separate buffer.
struct __attribute__((may_alias)) LoopingDecodedSampleStreamState {
    unsigned pullEntry;
    unsigned releaseEntry;
    unsigned unk_08[5];
    unsigned char* decoder;
    unsigned position;
    unsigned loopStart;
    unsigned loopEnd;
    const unsigned char* loopData;
};
static_assert(offsetof(LoopingDecodedSampleStreamState, decoder) == 0x1c);
static_assert(offsetof(LoopingDecodedSampleStreamState, loopStart) == 0x24);
static_assert(sizeof(LoopingDecodedSampleStreamState) == 0x30);

class LoopingDecodedSampleStreamHandler final {
public:
    static int Setup(LoopingDecodedSampleStreamState*, unsigned char* parameters);
    static int Pull(LoopingDecodedSampleStreamState*, int wanted, void* unused, unsigned* output);
    static void* Release(LoopingDecodedSampleStreamState*);
    static unsigned Count(LoopingDecodedSampleStreamState*);
private:
    static int SetupIncoming(volatile unsigned* incoming);
    static int PullIncoming(volatile unsigned* incoming);
};

} // namespace nfs::audio
