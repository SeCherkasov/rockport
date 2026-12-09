#pragma once

#include <cstddef>
#include "game/audio/codec/codec_decoder.h"

namespace nfs::audio {

// The third installed decoder-handler kind reserves 0x3c bytes. It returns
// consumed queue samples on the next pull, and owns one separate decoder.
struct __attribute__((may_alias)) QueuedDecodedSampleStreamState {
    unsigned pullEntry;
    unsigned releaseEntry;
    unsigned unk_08[5];
    const unsigned char* buffer;
    unsigned entrySamples;
    int channel;
    unsigned samplesOwed;
    unsigned short frameOffset;
    unsigned char unk_2e[2];
    int tagMode;
    CodecDecoder* decoder;
    unsigned char entry;
    unsigned char unk_39[3];
};
static_assert(offsetof(QueuedDecodedSampleStreamState, buffer) == 0x1c);
static_assert(offsetof(QueuedDecodedSampleStreamState, entrySamples) == 0x20);
static_assert(offsetof(QueuedDecodedSampleStreamState, samplesOwed) == 0x28);
static_assert(offsetof(QueuedDecodedSampleStreamState, frameOffset) == 0x2c);
static_assert(offsetof(QueuedDecodedSampleStreamState, decoder) == 0x34);
static_assert(offsetof(QueuedDecodedSampleStreamState, entry) == 0x38);
static_assert(sizeof(QueuedDecodedSampleStreamState) == 0x3c);

class QueuedDecodedSampleStreamHandler final {
public:
    static CodecDecoder* Setup(QueuedDecodedSampleStreamState* state, unsigned char* parameters);
    static int Pull(QueuedDecodedSampleStreamState* state, int wanted, void* unused, unsigned* output);
    static void* Release(QueuedDecodedSampleStreamState* state);
private:
    static int PullIncoming(volatile unsigned* incoming);
    static void BindEntry(QueuedDecodedSampleStreamState* state, bool tagged,
                          CodecDecoder* snapshotDecoder, bool continued);
};
} // namespace nfs::audio
