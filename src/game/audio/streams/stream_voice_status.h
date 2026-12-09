#pragma once

namespace nfs::audio {
// Publishes stream, voice and rate words in native partial-result order.
class StreamVoiceStatus final {
public:
    static int Query(int handle, void* output);

private:
    static unsigned Begin(unsigned output);
    static unsigned long long Describe(unsigned record, unsigned output);
    static unsigned PublishMeasured(unsigned record, unsigned output, unsigned measured);
    static void PublishFallback(unsigned info, unsigned output, unsigned samples);
};
} // namespace nfs::audio
