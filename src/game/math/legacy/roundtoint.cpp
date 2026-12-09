#if defined(__x86_64__)
#include <emmintrin.h>
namespace nfs::math {
// CVTSS2SI follows MXCSR rounding and returns the same indefinite integer
// on invalid conversion as the original FISTP at 0x0086306A.
int Round_86306a(float value) {
    const double widened = value;
    return _mm_cvtsd_si32(_mm_set_sd(widened));
}
}
#else
#include "core/hook.h"
#include "core/original.h"

// A float rounded to a whole number by `fistp` under the running control
// word (to nearest unless someone changed it), in unassigned_28.obj. No
// caller or reference in the image; the placement is by content.

namespace nfs::math {
namespace {

// `fistp` under the running control word, as audio/oscillator.cpp and
// math/geom.cpp write it: a cast would truncate.
inline int RoundToInt(float value) {
    int answer;
    __asm__ volatile("fistpl %0" : "=m"(answer) : "t"(value) : "st");
    return answer;
}

}  // namespace

// 0x0086306A, 13 bytes. `fld` of the argument, `fistp` into the slot the
// `push ecx` made, that word answered. Cdecl, one word, `ret`.
int Round_86306a(float value) {
    return RoundToInt(value);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0086306a, nfs::math::Round_86306a);
NFS_DIAGNOSTIC_CODE(0x0086306a, nfs::math::Round_86306a);

#endif
