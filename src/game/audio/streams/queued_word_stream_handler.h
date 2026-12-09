#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"

namespace nfs::audio {

// The queued word-decoder kind reserves 0x3c bytes and owns an A8 decoder.
struct __attribute__((may_alias)) QueuedWordStreamState {
    std::uintptr_t pullEntry;
    std::uintptr_t releaseEntry;
    unsigned unk_08[5];
    void* decoder;
    std::uintptr_t buffer;
    unsigned entrySamples;
    unsigned position;
    int headerMode;
    int channel;
    unsigned samplesOwed;
    unsigned char entry;
    unsigned char unk_39[3];
};
#if defined(__i386__)
static_assert(offsetof(QueuedWordStreamState, decoder) == 0x1c);
static_assert(offsetof(QueuedWordStreamState, entrySamples) == 0x24);
static_assert(offsetof(QueuedWordStreamState, position) == 0x28);
static_assert(offsetof(QueuedWordStreamState, headerMode) == 0x2c);
static_assert(offsetof(QueuedWordStreamState, samplesOwed) == 0x34);
static_assert(offsetof(QueuedWordStreamState, entry) == 0x38);
static_assert(sizeof(QueuedWordStreamState) == 0x3c);
#endif

class QueuedWordStreamHandler final {
public:
    static void* Setup(QueuedWordStreamState* state, unsigned char* parameters);
    static int Pull(QueuedWordStreamState* state, int wanted, unsigned unused, unsigned* output);
    static void* Release(QueuedWordStreamState* state);
private:
    static int PullIncoming(volatile unsigned* incoming);
    static void ReadHeader(QueuedWordStreamState* state, unsigned packet,
                           volatile unsigned* incoming);
};
} // namespace nfs::audio
