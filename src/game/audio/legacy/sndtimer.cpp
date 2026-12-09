#include "game/audio/state/audio_clock_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// A countdown record of the sound driver: a float clock at +0x00 that runs
// up by the frame time until it reaches the whole-number limit at +0x0C.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00819B49, 71 bytes. A set +0x08 zeroes the clock first. A clock below
// 0.0 (0x00890968; `test ah,0x1` with `jne`, unordered too) is idle: +0x04
// cleared, answer 0. A clock at or past the limit +0x0C (the whole number
// loaded with `fild` and compared to it: `test ah,0x41` with `jp`, so only
// "limit below" and "equal" fall through) becomes -1.0 with +0x04 set and
// answer 1. Otherwise the step at 0x009C1B54 is added (rounded into +0x00),
// +0x04 cleared, answer 0. Nothing calls it directly. Cdecl, bare `ret`.
int Tick_819b49(void* self) {
    if (At<int>(self, 0x8) != 0) {
        At<float>(self, 0x0) = 0.0f;
    }
    const float clock = At<float>(self, 0x0);
    if (!(clock >= Global<const float>(NFS_AT(sharedFloatZero)))) {
        At<unsigned char>(self, 0x4) = 0;
        return 0;
    }
    const long double limit = static_cast<long double>(At<int>(self, 0xc));
    if (limit <= clock) {
        At<float>(self, 0x0) = -1.0f;
        At<unsigned char>(self, 0x4) = 1;
        return 1;
    }
    At<float>(self, 0x0) = static_cast<float>(
        static_cast<long double>(::nfs::audio::AudioUpdateRate()) + clock);
    At<unsigned char>(self, 0x4) = 0;
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819B49, nfs::audio::Tick_819b49);
NFS_DIAGNOSTIC_CODE(0x00819B49, nfs::audio::Tick_819b49);
