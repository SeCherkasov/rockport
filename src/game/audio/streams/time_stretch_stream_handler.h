#pragma once
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) TimeStretchStreamState {
    unsigned pullEntry;
    unsigned releaseEntry;
    void* source;
    unsigned unk_0c[3];
    unsigned short kind;
    unsigned char mode;
    unsigned char unk_1b;
    unsigned char* cursor;
    int slot;
    float scale;
    float error;
    int blockSize;
    int inputAvailable;
    int tailCount;
    int outputAvailable;
    unsigned unk_3c;
    unsigned char workspace[0x17e8];
    void* scratch;
    int scratchCapacity;
    int inlineBytes;
};
static_assert(offsetof(TimeStretchStreamState, cursor) == 0x1c);
static_assert(offsetof(TimeStretchStreamState, scratch) == 0x1828);
static_assert(sizeof(TimeStretchStreamState) == 0x1834);

class TimeStretchStreamHandler final {
public:
    static int Configure(TimeStretchStreamState*, const unsigned char*, int slot);
    static int Pull(TimeStretchStreamState*, int frames, void* input, void* output);
    static void* Release(TimeStretchStreamState*);
private:
    static int ConfigureIncoming(volatile unsigned*);
    static int PullIncoming(volatile unsigned*);
};
} // namespace nfs::audio
