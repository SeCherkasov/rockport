#pragma once

namespace nfs::audio {
// SNDAEMSI weighted-event record: the source record, event base/count,
// current event and update gate occupy its five original DWORD cells.
class RandomWeightedSelection final {
public:
    static unsigned Update(void* state) __attribute__((naked, noipa));
private:
    static unsigned Choose(void* state, unsigned weights, unsigned draw)
        __attribute__((noipa, force_align_arg_pointer));
};
} // namespace nfs::audio
