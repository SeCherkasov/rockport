#pragma once

namespace nfs::audio {

// Sorts and drains the shared pointer-word request batch at 0x009933AC.
// The vector prefix is borrowed; callbacks retain their established contracts.
class SpeechRequestBatch final {
public:
    static void Drain();
};

}  // namespace nfs::audio
