#include <emmintrin.h>
#include "game/math/transforms/transform.h"

namespace nfs::math {

void Matrix4::CopyTo(Matrix4& result) const {
    const void* source = this;
    void* destination = &result;
    CopyArguments(destination, source);
}

// Rows are captured and published in order, including partial overlap.
// Keep x87 loads for the middle words and the caller's source cell as scratch.
void Matrix4::CopyArguments(void* const& destination, const void*& source) {
#if defined(__x86_64__)
    using RawWord = unsigned __attribute__((may_alias));
    const auto* input = static_cast<const volatile RawWord*>(source);
    auto* output = static_cast<volatile RawWord*>(destination);
    for (unsigned row = 0; row != 4; ++row) {
        const unsigned last = input[row * 4 + 3];
        const unsigned y = input[row * 4 + 1];
        const unsigned z = input[row * 4 + 2];
        const unsigned x = input[row * 4];
        // CVTSS2SD/CVTSD2SS quiet signalling NaNs like FLD/FSTP32.
        const auto quiet = [](unsigned bits) {
            const __m128 value = _mm_castsi128_ps(_mm_cvtsi32_si128(bits));
            return unsigned(_mm_cvtsi128_si32(_mm_castps_si128(
                _mm_cvtsd_ss(_mm_setzero_ps(), _mm_cvtss_sd(_mm_setzero_pd(), value)))));
        };
        output[row * 4 + 1] = quiet(y);
        output[row * 4] = x;
        if (row == 3) {
            output[row * 4 + 3] = last;
            output[row * 4 + 2] = quiet(z);
        } else {
            output[row * 4 + 2] = quiet(z);
            output[row * 4 + 3] = last;
        }
    }
#else
    unsigned sourceAddress = reinterpret_cast<unsigned>(static_cast<const void* const volatile&>(source));
    unsigned eaxReply, edxReply;
    asm volatile(
        "movl 12(%%ecx), %%eax\n\t"
        "flds 4(%%ecx)\n\t"
        "flds 8(%%ecx)\n\t"
        "movl 0(%%ecx), %%edx\n\t"
        "movl %%eax, %[sourceWord]\n\t"
        "fxch %%st(1)\n\t"
        "movl %[out], %%eax\n\t"
        "fstps 4(%%eax)\n\t"
        "movl %%edx, 0(%%eax)\n\t"
        "movl %[sourceWord], %%edx\n\t"
        "fstps 8(%%eax)\n\t"
        "movl %%edx, 12(%%eax)\n\t"
        "movl 28(%%ecx), %%edx\n\t"
        "flds 20(%%ecx)\n\t"
        "flds 24(%%ecx)\n\t"
        "movl %%edx, %[sourceWord]\n\t"
        "movl 16(%%ecx), %%edx\n\t"
        "fxch %%st(1)\n\t"
        "fstps 20(%%eax)\n\t"
        "movl %%edx, 16(%%eax)\n\t"
        "movl %[sourceWord], %%edx\n\t"
        "fstps 24(%%eax)\n\t"
        "movl %%edx, 28(%%eax)\n\t"
        "movl 44(%%ecx), %%edx\n\t"
        "flds 36(%%ecx)\n\t"
        "flds 40(%%ecx)\n\t"
        "movl %%edx, %[sourceWord]\n\t"
        "movl 32(%%ecx), %%edx\n\t"
        "fxch %%st(1)\n\t"
        "fstps 36(%%eax)\n\t"
        "movl %%edx, 32(%%eax)\n\t"
        "movl %[sourceWord], %%edx\n\t"
        "fstps 40(%%eax)\n\t"
        "movl %%edx, 44(%%eax)\n\t"
        "flds 52(%%ecx)\n\t"
        "movl 60(%%ecx), %%edx\n\t"
        "flds 56(%%ecx)\n\t"
        "movl 48(%%ecx), %%ecx\n\t"
        "fxch %%st(1)\n\t"
        "movl %%edx, %[sourceWord]\n\t"
        "fstps 52(%%eax)\n\t"
        "movl %%ecx, 48(%%eax)\n\t"
        "movl %%edx, 60(%%eax)\n\t"
        "fstps 56(%%eax)"
        : "=&a"(eaxReply), "+c"(sourceAddress), "=&d"(edxReply),
          [sourceWord] "+m"(source)
        : [out] "m"(destination)
        : "memory", "st", "st(1)");
#endif
}

}  // namespace nfs::math
