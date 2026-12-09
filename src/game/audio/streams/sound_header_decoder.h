#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::audio {
// Output images retain the middleware's packed file and channel layout.
struct SoundHeaderFormat {
    unsigned short rate;
    unsigned char channels;
    unsigned char bits;
};
struct SoundHeaderStream {
    unsigned char settings[8];
    unsigned short flags;
    unsigned short unk_0a;
    unsigned short angles[6];
    unsigned payloads[6];
    unsigned payloadBytes[6];
    unsigned chunkStarts[4];
    unsigned chunkBytes[4];
};
struct SoundHeaderLayout {
    unsigned frames;
    unsigned channelOffsets[6];
};
static_assert(sizeof(SoundHeaderFormat) == 4);
static_assert(sizeof(SoundHeaderStream) == 0x68);
static_assert(offsetof(SoundHeaderStream, payloads) == 0x18);
static_assert(offsetof(SoundHeaderStream, chunkBytes) == 0x58);
static_assert(sizeof(SoundHeaderLayout) == 0x1c);

class SoundHeaderDecoder final {
public:
    static int Initialize(void* stream);
    // Native reuses the data argument's physical word as the chunk cursor.
    static void Decode(unsigned bias, const void* data, void* format,
                       void* stream, void* layout, void* foreign);
private:
    static void DecodeIncoming(volatile unsigned* incoming);
};
} // namespace nfs::audio
