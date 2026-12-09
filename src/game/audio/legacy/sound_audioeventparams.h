#pragma once

#include <cstddef>

namespace nfs::audio {

// Sound::AudioEventParams, as its methods read it. Offsets are from the
// bodies at 0x004AAEE0; the size is not known (no constructor read).
struct Sound_AudioEventParams {
    unsigned field_0;
    unsigned char pad_4[0xc];
    unsigned field_10;
    unsigned char pad_14[0xc];
    unsigned field_20;
    unsigned char pad_24[0xc];
    unsigned field_30;
    unsigned char pad_34[0xc];
    unsigned field_40;
    unsigned field_44;
};

static_assert(offsetof(Sound_AudioEventParams, field_0) == 0x0);
static_assert(offsetof(Sound_AudioEventParams, field_10) == 0x10);
static_assert(offsetof(Sound_AudioEventParams, field_20) == 0x20);
static_assert(offsetof(Sound_AudioEventParams, field_30) == 0x30);
static_assert(offsetof(Sound_AudioEventParams, field_40) == 0x40);
static_assert(offsetof(Sound_AudioEventParams, field_44) == 0x44);

}  // namespace nfs::audio
