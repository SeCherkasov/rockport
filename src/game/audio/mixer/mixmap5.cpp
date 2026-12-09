#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// A neighbour of the float-to-int leaves that audio/mixmap2.cpp,
// audio/mixmap3.cpp and audio/mixmap4.cpp register at 0x008195C8,
// 0x008195D5 and 0x008195FD; this one lowers the value by a half first.
// Belongs next to audio/mixmap4.cpp.

namespace nfs::audio {
namespace {

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x008195E2, 27 bytes. `value - 0.5f` (the half at 0x008933D4), rounded
// to float in the argument's own slot (`fstp [ebp+8]`), loaded again and
// converted with `fistp` under the current rounding mode -- a cast would
// truncate. Not referenced in the image. Cdecl, one word, bare `ret`;
// answers the integer.
int RoundBelowHalf_8195e2(float value) {
    volatile float lowered = value - Constant(NFS_AT(sharedGeneralHalf));
    const float reloaded = lowered;
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(reloaded) : "st");
    return result;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008195e2, nfs::audio::RoundBelowHalf_8195e2);
NFS_DIAGNOSTIC_CODE(0x008195e2, nfs::audio::RoundBelowHalf_8195e2);
