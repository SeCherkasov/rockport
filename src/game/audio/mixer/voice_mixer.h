#pragma once

namespace nfs::audio {

// Mixes the existing voice chains into their published channel buffers.
// The service borrows all records and buffers; it declares no object layout.
class VoiceMixer final {
public:
    static void Mix(int samples);

private:
    static void MixVoiceChannels(void* voice, int samples, void* first,
                                 void* weights, void** buffers, int* taken);
};

} // namespace nfs::audio
