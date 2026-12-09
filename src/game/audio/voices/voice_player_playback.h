#pragma once

namespace nfs::audio {
// Starts the library's 0x88-byte player using its 0x90-byte voice description.
class VoicePlayerPlayback final {
public:
    static int Start(int voice, unsigned first, unsigned second,
                     unsigned unused4, unsigned unused5, unsigned left,
                     unsigned right, const void* levels, const void* places,
                     const void* rates, unsigned unused11, int extra);
    static int Notify(int voice, unsigned value);
private:
    static int StartIncoming(volatile unsigned* incoming);
    static int NotifyIncoming(const volatile unsigned* incoming);
};
} // namespace nfs::audio
