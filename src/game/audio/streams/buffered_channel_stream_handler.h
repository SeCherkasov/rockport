#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {
// Dispatch kind 0x34 borrows a channel and its current sample buffer.
struct __attribute__((may_alias)) BufferedChannelStreamState {
    unsigned pullEntry;
    unsigned unk_04[6];
    unsigned buffer;
    unsigned length;
    unsigned position;
    int channel;
    unsigned owed;
    unsigned char wide;
    unsigned char entry;
    unsigned char unk_32[2];
};
static_assert(offsetof(BufferedChannelStreamState, buffer) == 0x1c);
static_assert(offsetof(BufferedChannelStreamState, owed) == 0x2c);
static_assert(offsetof(BufferedChannelStreamState, entry) == 0x31);
static_assert(sizeof(BufferedChannelStreamState) == 0x34);

class BufferedChannelStreamHandler final {
public:
    static int Setup(BufferedChannelStreamState*, unsigned char* source);
    static int Pull(BufferedChannelStreamState*, int wanted, unsigned unused, float* output);
private:
    static int SetupIncoming(volatile unsigned*);
    static int PullIncoming(volatile unsigned*);
    static bool AcquireBuffer(BufferedChannelStreamState*, volatile unsigned*);
    static void Widen(BufferedChannelStreamState*, unsigned position, int count, unsigned output);
};
} // namespace nfs::audio
