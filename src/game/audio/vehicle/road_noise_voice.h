#pragma once

#include <cstddef>

namespace nfs::audio::road_noise_detail {
// Parameters passed to the existing sound-library boundary, preceded by its handle.
struct __attribute__((may_alias)) Voice {
    void* handle;
    int mode;
    int level;
    int pitch;
    int pan;
    int unk_14;
    int unk_18;
    int unk_1c;
    int unk_20;
    int unk_24;
    int unk_28;
    int trailing;
};
static_assert(sizeof(Voice) == 0x30);
static_assert(offsetof(Voice, mode) == 4);
static_assert(offsetof(Voice, trailing) == 0x2c);

inline volatile Voice& VoiceAt(void* allocation) {
    return *static_cast<volatile Voice*>(allocation);
}
}  // namespace nfs::audio::road_noise_detail
