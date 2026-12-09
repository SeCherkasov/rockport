#pragma once

namespace nfs::audio {
// SNDAEMSI shuffled-event sequence: flag offset, entry width/wrap state,
// event bias, position/count and current event precede the packed table.
class ShuffledEventSequence final {
public:
    static unsigned Draw(void* sequence) __attribute__((naked, noipa));
private:
    static unsigned SwapNext(void* sequence, unsigned position, unsigned pick)
        __attribute__((noipa, force_align_arg_pointer));
};
} // namespace nfs::audio
