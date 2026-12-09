#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/legacy/soundai.h"

namespace nfs::b16 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b16


namespace nfs::audio {

// =========================================================== unknown ====

using nfs::b16::At;

// 0x00701510. Yes when the counter at +0x104 has reached the signed byte at
// +0xB0 of the settings block, and otherwise when the value at +0x140 is at
// least the threshold at +0x94 of the same block.
//
// The float half is written as `>=` and not as `!(a < b)`. The original reads
// `test ah,1` and jumps on the borrow being CLEAR, and an unordered compare
// sets that borrow along with everything else -- so a NaN answers no, which is
// what `>=` gives and what the negation would not.
unsigned char NFS_THISCALL SoundAI_IsHighIntensity(void* self) {
    auto* const soundAI = static_cast<::nfs::audio::SoundAI*>(self);
    void* const settings = soundAI->field_184;
    const int limit = At<signed char>(settings, 0xb0);
    if (soundAI->field_104 >= limit) {
        return 1u;
    }
    return soundAI->field_140 >= At<float>(settings, 0x94) ? 1u : 0u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00701510, nfs::audio::SoundAI_IsHighIntensity);
NFS_DIAGNOSTIC_CODE(0x00701510, nfs::audio::SoundAI_IsHighIntensity);
