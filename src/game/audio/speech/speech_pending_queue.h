#pragma once

namespace nfs::audio {

// The shared queue contains borrowed 0x2c-byte request records. The requester
// remains the speech module passed to the established cache entry providers.
class SpeechPendingQueue {
public:
    static void Drain(void* requester);

private:
    struct DrainOperation {
        void* requester;
        unsigned char* record;
    };

    static bool Prepare(DrainOperation& operation);
    static void ResolveFront(DrainOperation& operation);
    static void CreateForSink(DrainOperation& operation);
    static bool EraseFront(DrainOperation& operation);
};

} // namespace nfs::audio
