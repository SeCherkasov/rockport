#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct StreamVoiceCell {
    StreamVoiceCell* next;
    StreamVoiceCell* previous;
    void* decoder;
    unsigned name;
    unsigned char unk_10[0x10];
    int tag;
    unsigned char unk_24[4];
};
struct StreamVoiceList {
    StreamVoiceCell* first;
    StreamVoiceCell* last;
    unsigned count;
};
// Native stream prefix, not its complete allocation size.
struct StreamVoiceState {
    void* payload;
    unsigned unk_04;
    int registration;
    unsigned generation;
    unsigned char unk_10;
    signed char externalPayload;
    unsigned char unk_12[0x10e];
    StreamVoiceList live;
    StreamVoiceList idle;
    StreamVoiceCell* current;
};
static_assert(sizeof(StreamVoiceCell) == 0x28);
static_assert(offsetof(StreamVoiceCell, name) == 0x0c);
static_assert(offsetof(StreamVoiceCell, tag) == 0x20);
static_assert(offsetof(StreamVoiceState, externalPayload) == 0x11);
static_assert(offsetof(StreamVoiceState, live) == 0x120);
static_assert(offsetof(StreamVoiceState, idle) == 0x12c);
static_assert(offsetof(StreamVoiceState, current) == 0x138);

class StreamVoicePool {
public:
    static int Start(int stream, int tag, int first, int second, int mode);
    static void* Recycle(int name);
    static int Close(int stream);
    static void* Find(int name);

    static int StartIncoming(volatile unsigned* input);
    static int CloseIncoming(volatile unsigned* input);
};
}  // namespace nfs::audio
