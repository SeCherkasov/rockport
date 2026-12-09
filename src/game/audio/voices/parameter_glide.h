#pragma once

namespace nfs::audio {
// One scheduled voice-parameter ramp: advance/clamp, publish the mapped child
// parameter, then retire the node when its step reaches zero.
class AudioParameterGlide final {
public:
    static unsigned Tick(void* glide);
private:
    static unsigned long long AdvanceAndOwner(unsigned glide);
    static unsigned long long ResolveVoiceRecord(unsigned voice, unsigned glide,
        volatile unsigned* frame, unsigned savedEdi);
    static unsigned long long ChildRecord(unsigned record, unsigned mapEntry,
        unsigned voices);
};
} // namespace nfs::audio
