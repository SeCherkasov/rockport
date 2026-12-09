#pragma once

#include "core/original.h"
#include "game/audio/voices/stream_voice_pool.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) VoiceStreamChannel {
    union {
        float level;
        unsigned levelBits;
    };
    unsigned char flags;
    unsigned char index;
    unsigned char unk_06[2];
    float gain;
    unsigned char unk_0c[0x18];
};
struct __attribute__((may_alias)) VoiceStreamBuffer {
    VoiceStreamBuffer* next;
    VoiceStreamBuffer* previous;
    void* decoder;
    unsigned name;
    unsigned unk_10;
    unsigned position;
    unsigned end;
    unsigned remaining;
    int tag;
    unsigned unk_24;
};
struct __attribute__((may_alias)) VoiceStreamRestart {
    unsigned unk_00[6];
    unsigned headerPending;
    unsigned unk_1c[19];
};
struct __attribute__((may_alias)) VoiceStreamHeader {
    void* payload;
    int unk_04;
    int registration;
    unsigned generation;
    unsigned char state;
    unsigned char externalPayload;
    unsigned char ready;
    unsigned char unk_13;
    unsigned position;
    unsigned restartPosition;
    unsigned activeHeader[0x1a];
    union {
        unsigned restartHeader[0x1a];
        VoiceStreamRestart restart;
    };
    signed char pattern[0x18];
    float* gains;
    unsigned char unk_108[0x18];
    StreamVoiceList live;
    StreamVoiceList idle;
    StreamVoiceCell* current;
    VoiceStreamChannel channels[6];
};
static_assert(sizeof(VoiceStreamChannel) == 0x24);
static_assert(offsetof(VoiceStreamChannel, flags) == 4);
static_assert(offsetof(VoiceStreamChannel, index) == 5);
static_assert(offsetof(VoiceStreamChannel, gain) == 8);
static_assert(sizeof(VoiceStreamBuffer) == 0x28);
static_assert(offsetof(VoiceStreamBuffer, name) == 0x0c);
static_assert(offsetof(VoiceStreamBuffer, position) == 0x14);
static_assert(offsetof(VoiceStreamBuffer, end) == 0x18);
static_assert(offsetof(VoiceStreamBuffer, remaining) == 0x1c);
static_assert(offsetof(VoiceStreamBuffer, tag) == 0x20);
static_assert(sizeof(VoiceStreamRestart) == 0x68);
static_assert(offsetof(VoiceStreamHeader, payload) == 0);
static_assert(offsetof(VoiceStreamHeader, unk_04) == 4);
static_assert(offsetof(VoiceStreamHeader, registration) == 8);
static_assert(offsetof(VoiceStreamHeader, generation) == 0x0c);
static_assert(offsetof(VoiceStreamHeader, state) == 0x10);
static_assert(offsetof(VoiceStreamHeader, externalPayload) == 0x11);
static_assert(offsetof(VoiceStreamHeader, ready) == 0x12);
static_assert(offsetof(VoiceStreamHeader, position) == 0x14);
static_assert(offsetof(VoiceStreamHeader, restartPosition) == 0x18);
static_assert(offsetof(VoiceStreamHeader, activeHeader) == 0x1c);
static_assert(offsetof(VoiceStreamHeader, restartHeader) == 0x84);
static_assert(offsetof(VoiceStreamHeader, restart.headerPending) == 0x9c);
static_assert(offsetof(VoiceStreamHeader, pattern) == 0xec);
static_assert(offsetof(VoiceStreamHeader, gains) == 0x104);
static_assert(offsetof(VoiceStreamHeader, live) == 0x120);
static_assert(offsetof(VoiceStreamHeader, idle) == 0x12c);
static_assert(offsetof(VoiceStreamHeader, current) == 0x138);
static_assert(offsetof(VoiceStreamHeader, channels) == 0x13c);
static_assert(sizeof(VoiceStreamHeader) == 0x214);

class VoiceStreamService {
public:
    static int Open(const signed char* pattern, int voices, int extent,
                    void* storage, int bytes, void* adopted, int external);
    static int ReleaseBlock(void* block);
    static void* Consume(void* context, unsigned count, void* stream);
    static int Dispatch(int slot, void* message);
    static int Pump();
    static int CloseAll();
    static int OpenIncoming(volatile unsigned* input);
};
}  // namespace nfs::audio
