#pragma once

#include <cstddef>

namespace nfs::audio {

// The handler table reserves 0x2c bytes for this kind. The decoder itself is
// separately allocated and owns the compressed-data cursor and detail state.
struct __attribute__((may_alias)) DecodedSampleStreamState {
    unsigned pullEntry;
    unsigned releaseEntry;
    unsigned unk_08[5];
    unsigned sampleLimit;
    unsigned samplesTaken;
    int tagMode;
    unsigned char* decoder;
};
static_assert(offsetof(DecodedSampleStreamState, sampleLimit) == 0x1c);
static_assert(offsetof(DecodedSampleStreamState, samplesTaken) == 0x20);
static_assert(offsetof(DecodedSampleStreamState, decoder) == 0x28);
static_assert(sizeof(DecodedSampleStreamState) == 0x2c);

class DecodedSampleStreamHandler final {
public:
    static int Setup(DecodedSampleStreamState* state, unsigned char* parameters);
    static int Pull(DecodedSampleStreamState* state, int wanted,
                    void* unused, float* output);
    static void* Release(DecodedSampleStreamState* state);
    static unsigned Count(DecodedSampleStreamState* state);
private:
    static int SetupIncoming(volatile unsigned* incoming);
    static int PullIncoming(volatile unsigned* incoming);
};

} // namespace nfs::audio
