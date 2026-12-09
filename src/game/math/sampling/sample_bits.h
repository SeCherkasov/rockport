#pragma once
#if defined(__x86_64__)
#include <emmintrin.h>
namespace nfs::math {
// FLD32/FSTP32 preserves zeros and quiets signaling NaNs. The widening
// conversion and opaque register keep that operation from becoming a MOV.
inline float QuietSample(unsigned bits) {
    const __m128 value = _mm_castsi128_ps(_mm_cvtsi32_si128(__builtin_bit_cast(int, bits)));
    __m128d widened = _mm_cvtss_sd(_mm_setzero_pd(), value);
    asm volatile("" : "+x"(widened));
    return _mm_cvtss_f32(_mm_cvtsd_ss(_mm_setzero_ps(), widened));
}
} // namespace nfs::math
#endif
