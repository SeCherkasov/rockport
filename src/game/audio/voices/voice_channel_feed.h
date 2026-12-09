#pragma once

namespace nfs::audio {
// Appends encoded blocks to selected engine channels and sends collected runs.
class VoiceChannelFeed final {
public:
    static int Feed(void* engine, const void* data, unsigned size, unsigned flag);
    static void Flush(unsigned now, unsigned flag, void* channel, void* engine);

    // Compatibility entry: CL flag, ESI channel, EDI engine, one cdecl tick.
    static void FlushEntry(unsigned now);
private:
    static int FeedIncoming(const volatile unsigned* incoming);
    static void FlushIncoming(unsigned flag, void* channel, void* engine,
                              const volatile unsigned* incomingTick);
};
} // namespace nfs::audio
