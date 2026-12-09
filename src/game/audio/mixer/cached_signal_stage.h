#pragma once

#include <cstddef>

namespace nfs::audio {

struct __attribute__((may_alias)) CachedSignalState {
    unsigned pullEntry;
    unsigned releaseEntry;
    void* source;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned unk_14;
    unsigned short size;
    unsigned char sourceFlag;
    unsigned char active;
    void* samples;
    int capacity;
    unsigned short replayed;
    unsigned short refreshNeeded;
};
static_assert(sizeof(CachedSignalState) == 0x28);
static_assert(offsetof(CachedSignalState, source) == 8);
static_assert(offsetof(CachedSignalState, samples) == 0x1c);
static_assert(offsetof(CachedSignalState, capacity) == 0x20);
static_assert(offsetof(CachedSignalState, replayed) == 0x24);
static_assert(offsetof(CachedSignalState, refreshNeeded) == 0x26);

// One upstream block is cached for a second graph branch. A replay requests a
// refresh on the next pull; resizing alone does not change that protocol.
class CachedSignalStage {
public:
    static int Initialize(CachedSignalState* state);
    static void* Release(CachedSignalState* state);
    static int Pull(CachedSignalState* state, int frames, void* input, void* output);

private:
    static int PullIncoming(volatile unsigned* incoming);
    static void EnsureCapacity(CachedSignalState* state, int frames, unsigned bytes);
};

} // namespace nfs::audio
