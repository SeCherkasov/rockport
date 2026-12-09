#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"

// Where a scaled position lands inside a loop window; used by the rule
// interpreter at 0x0082EFB0.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace

// 0x0082FAF0, 141 bytes. The ratio is bits 4..7 of the record's first word
// over `divisor`, kept wide. `step` times it is rounded to float (`fstp`),
// as is the unsigned record +0x4. The position is `offset` times the ratio
// times that float, truncated by _ftol2. The window ends at +0x8 and is
// +0x14 long. A position below both the window's start and its end is
// advanced by the truncated product of the two floats until it passes the
// start or reaches the end (signed); past the end it becomes end plus the
// first position. Answers the position less the window's start. Cdecl,
// `ret`.
int Place_82faf0(int step, int divisor, int offset, void* record) {
    const unsigned index = (At<unsigned>(record, 0x0) >> 4) & 0xfu;
    const long double ratio =
        static_cast<long double>(static_cast<int>(index)) /
        static_cast<long double>(divisor);
    const int end = At<int>(record, 0x8);
    const int start = end - At<int>(record, 0x14);
    volatile float stride = static_cast<long double>(step) * ratio;
    volatile float rate = static_cast<float>(At<unsigned>(record, 0x4));
    const int first = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(offset) * ratio *
        static_cast<long double>(static_cast<float>(rate)));
    int position = first;
    if (first < start && first < end) {
        const int advance = ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(static_cast<float>(rate)) *
            static_cast<long double>(static_cast<float>(stride)));
        do {
            position += advance;
        } while (position <= start && position < end);
    }
    if (position > end) {
        position = end + first;
    }
    return position - start;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082FAF0, nfs::audio::Place_82faf0);
NFS_DIAGNOSTIC_CODE(0x0082FAF0, nfs::audio::Place_82faf0);
