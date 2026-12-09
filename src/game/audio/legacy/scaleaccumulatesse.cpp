#include <xmmintrin.h>

#include "core/hook.h"
#include "core/original.h"

// The SSE form of the mixer's scale-and-accumulate routine. 0x00822BEC
// (SelectMixRoutines_822bec, audio/movevoicetoidle.cpp) stores it in the slot
// 0x009C2524 when bit 1 of the flag byte 0x009C218F is set, the plain
// form 0x008251F0 (math/geom3.cpp, ScaleAndAccumulate) otherwise;
// audio/voicemix.cpp and audio/rampsettings.cpp call the slot.

namespace nfs::audio {

// 0x00825270, 159 bytes. destination[i] = source[i] * scale +
// destination[i], walked backwards from `count`. While the count is not a
// multiple of 16 or either array is not 16-aligned (`test r,0xf`, in that
// order), one element is done with scalar SSE (`mulss`, then `addss` of
// the destination) and the count lowered; reaching zero ends the body.
// Otherwise sixteen at a time: four aligned quadruples of the source
// (`movaps`) times the broadcast scale (`shufps 0`), plus the destination
// quadruples (`addps` from memory), stored back (`movaps`); the count is
// lowered by 16 while it stays above zero (`sub; jg`, signed). The vector
// loop runs at least once, so a count of zero with both arrays aligned
// does the sixteen elements before them, as the original does. cdecl, four
// words, bare `ret`.
__attribute__((target("sse"))) void ScaleAndAccumulate_825270(
    int count, float scale, const float* source, float* destination) {
    const __m128 factor = _mm_load_ss(&scale);
    const __m128 broadcast = _mm_shuffle_ps(factor, factor, 0x0);
    for (;;) {
        if ((count & 0xf) == 0 &&
            (reinterpret_cast<unsigned>(source) & 0xfu) == 0u &&
            (reinterpret_cast<unsigned>(destination) & 0xfu) == 0u) {
            break;
        }
        __m128 value = _mm_load_ss(source + count - 1);
        value = _mm_mul_ss(value, broadcast);
        value = _mm_add_ss(value, _mm_load_ss(destination + count - 1));
        _mm_store_ss(destination + count - 1, value);
        count -= 1;
        if (count == 0) {
            return;
        }
    }
    do {
        __m128 a = _mm_load_ps(source + count - 0x10);
        __m128 b = _mm_load_ps(source + count - 0xc);
        __m128 c = _mm_load_ps(source + count - 0x8);
        __m128 d = _mm_load_ps(source + count - 0x4);
        a = _mm_mul_ps(a, broadcast);
        b = _mm_mul_ps(b, broadcast);
        c = _mm_mul_ps(c, broadcast);
        d = _mm_mul_ps(d, broadcast);
        a = _mm_add_ps(a, _mm_load_ps(destination + count - 0x10));
        b = _mm_add_ps(b, _mm_load_ps(destination + count - 0xc));
        c = _mm_add_ps(c, _mm_load_ps(destination + count - 0x8));
        d = _mm_add_ps(d, _mm_load_ps(destination + count - 0x4));
        _mm_store_ps(destination + count - 0x10, a);
        _mm_store_ps(destination + count - 0xc, b);
        _mm_store_ps(destination + count - 0x8, c);
        _mm_store_ps(destination + count - 0x4, d);
        count -= 0x10;
    } while (count > 0);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00825270, nfs::audio::ScaleAndAccumulate_825270);
NFS_DIAGNOSTIC_CODE(0x00825270, nfs::audio::ScaleAndAccumulate_825270);
