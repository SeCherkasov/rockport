#include "platform/clock.h"
#include "core/hook.h"
#include "core/original.h"

// The millisecond clock of a voice's timer (the object MakeVoice_7f7fcd,
// frontend/makevoice.cpp, builds and ClockResync, audio/clockresync.cpp,
// reads): +0x00 the last reading, +0x08 a sixty-four bit count, +0x10 the
// rate in 1/0x1000 steps.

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

// Import slot 0x008903E8, WINMM!timeGetTime: stdcall, no arguments.
using Time7f8286Fn = unsigned NFS_STDCALL();

// 0x007F8286, 54 bytes. The counter is read through the import slot and
// the step since +0x00 is added to the count at +0x08: as it is when the
// rate at +0x10 is 0x1000, otherwise as the unsigned 64-bit product
// step * rate shifted right by 12 (`mul`, `shrd`/`shr`, `add`/`adc`). The
// reading becomes the new +0x00. Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Advance_7f8286(void* self) {
    const unsigned now = ::nfs::platform::MultimediaTicks();
    const unsigned step = now - At<unsigned>(self, 0x0);
    const unsigned rate = At<unsigned>(self, 0x10);
    unsigned long long& count = At<unsigned long long>(self, 0x8);
    if (rate == 0x1000u) {
        count += step;
    } else {
        count += (static_cast<unsigned long long>(step) * rate) >> 12;
    }
    At<unsigned>(self, 0x0) = now;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007f8286, nfs::audio::Advance_7f8286);
NFS_DIAGNOSTIC_CODE(0x007f8286, nfs::audio::Advance_7f8286);
