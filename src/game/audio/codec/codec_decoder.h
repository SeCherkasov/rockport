#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// The i686 handlers allocate 0xd68 bytes; the native owner keeps typed
// pointers and frame storage. Neither layout is a serialized packet format.
struct __attribute__((may_alias)) CodecDecoder {
#if defined(__x86_64__)
    const unsigned char* byteCursor;
    unsigned currentByte;
    unsigned bitCount;
    int interleaved;
    int coefficientThreshold;
    float levels[64];
    float parameters[12];
    float synthesisHistory[12];
    float history[324];
    float output[432];
    int frameRemaining;
    const unsigned char* blockStart;
    unsigned char* copyDestination;
    short tableCount;
    short tableIndex;
    int samplesAvailable;
    unsigned bufferBytes;
    int detailed;
    int tableFollows;
    int streamForm;
#else
    const unsigned char* byteCursor;
    unsigned currentByte;
    unsigned bitCount;
    unsigned char frameStorage[0xd44 - 0x0c];
    int frameRemaining;
    const unsigned char* blockStart;
    unsigned copyDestination;
    short tableCount;
    short tableIndex;
    int samplesAvailable;
    unsigned bufferBytes;
    int detailed;
    int tableFollows;
    int streamForm;

#endif

    static CodecDecoder* NFS_THISCALL Reset(CodecDecoder* decoder);
    static void* NFS_THISCALL Snapshot(CodecDecoder* decoder, void* output);
    static void NFS_THISCALL Restore(CodecDecoder* decoder, const unsigned* source,
                                    unsigned unused);
    static void NFS_THISCALL SetTagged(CodecDecoder* decoder, int value);
    static int NFS_THISCALL Begin(CodecDecoder* decoder, const unsigned char* data,
                                 unsigned bytes, unsigned samples);
    static int NFS_THISCALL TakeSamples(CodecDecoder* decoder, unsigned** cursor,
                                       int wanted);

private:
#if defined(__x86_64__)
    void ConsumeTableBlock();
#else
    static int BeginIncoming(CodecDecoder* decoder, volatile unsigned* incoming);
    static int TakeIncoming(CodecDecoder* decoder, volatile unsigned* incoming);
    void ConsumeTableBlock(volatile unsigned* incoming);
#endif
};
#if !defined(__x86_64__)
static_assert(offsetof(CodecDecoder, frameRemaining) == 0xd44);
static_assert(offsetof(CodecDecoder, blockStart) == 0xd48);
static_assert(offsetof(CodecDecoder, copyDestination) == 0xd4c);
static_assert(offsetof(CodecDecoder, tableCount) == 0xd50);
static_assert(offsetof(CodecDecoder, tableIndex) == 0xd52);
static_assert(offsetof(CodecDecoder, samplesAvailable) == 0xd54);
static_assert(offsetof(CodecDecoder, detailed) == 0xd5c);
static_assert(offsetof(CodecDecoder, streamForm) == 0xd64);
static_assert(sizeof(CodecDecoder) == 0xd68);
#endif
#if defined(__x86_64__)
// Mandatory host copy service; installation precedes decoder use.
using CodecNativeCopy = void* (*)(void*, const void*, unsigned);
void SetCodecNativeCopy(CodecNativeCopy copy);
void CopyCodecSamples(void* output, const void* input, unsigned bytes);
#endif

} // namespace nfs::audio
