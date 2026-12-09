#pragma once

namespace nfs::audio {
// Releases the playback, buffers and queued cells owned by a library slot.
class SoundVoiceSlot final {
public:
    static int Release(int handle);
private:
    static int ReleaseIncoming(const volatile unsigned* incoming);
};
} // namespace nfs::audio
