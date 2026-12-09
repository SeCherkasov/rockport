#pragma once

#include <cstddef>
#include <cstring>
#include <immintrin.h>

namespace uniform_equality {

inline unsigned Detect() {
#if defined(__i386__) || defined(__x86_64__)
    __builtin_cpu_init();
    if (__builtin_cpu_supports("avx2"))
        return 2;
    if (__builtin_cpu_supports("sse2"))
        return 1;
#endif
    return 0;
}

inline const unsigned features = Detect();

__attribute__((target("sse2"), noinline)) inline bool Sse2(
    const unsigned char* a, const unsigned char* b, std::size_t n) {
    if (_mm_movemask_epi8(_mm_cmpeq_epi8(
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(a)),
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(b)))) != 65535)
        return false;
    a += 16;
    b += 16;
    n -= 16;

    while (n >= 64) {
        const auto x0 = _mm_cmpeq_epi8(
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(a)),
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(b)));
        const auto x1 = _mm_cmpeq_epi8(
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(a + 16)),
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(b + 16)));
        const auto x2 = _mm_cmpeq_epi8(
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(a + 32)),
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(b + 32)));
        const auto x3 = _mm_cmpeq_epi8(
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(a + 48)),
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(b + 48)));
        if (_mm_movemask_epi8(_mm_and_si128(
                _mm_and_si128(x0, x1), _mm_and_si128(x2, x3))) != 65535)
            return false;
        a += 64;
        b += 64;
        n -= 64;
    }

    while (n >= 16) {
        if (_mm_movemask_epi8(_mm_cmpeq_epi8(
                _mm_loadu_si128(reinterpret_cast<const __m128i*>(a)),
                _mm_loadu_si128(reinterpret_cast<const __m128i*>(b)))) != 65535)
            return false;
        a += 16;
        b += 16;
        n -= 16;
    }
    return !n || std::memcmp(a, b, n) == 0;
}

__attribute__((target("avx2"), noinline)) inline bool Avx2(
    const unsigned char* a, const unsigned char* b, std::size_t n) {
    auto q = _mm256_xor_si256(
        _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a)),
        _mm256_loadu_si256(reinterpret_cast<const __m256i*>(b)));
    if (!_mm256_testz_si256(q, q))
        return false;
    a += 32;
    b += 32;
    n -= 32;

    while (n >= 128) {
        const auto x0 = _mm256_xor_si256(
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a)),
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(b)));
        const auto x1 = _mm256_xor_si256(
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a + 32)),
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(b + 32)));
        const auto x2 = _mm256_xor_si256(
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a + 64)),
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(b + 64)));
        const auto x3 = _mm256_xor_si256(
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a + 96)),
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(b + 96)));
        q = _mm256_or_si256(_mm256_or_si256(x0, x1), _mm256_or_si256(x2, x3));
        if (!_mm256_testz_si256(q, q))
            return false;
        a += 128;
        b += 128;
        n -= 128;
    }

    while (n >= 32) {
        q = _mm256_xor_si256(
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a)),
            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(b)));
        if (!_mm256_testz_si256(q, q))
            return false;
        a += 32;
        b += 32;
        n -= 32;
    }
    return !n || std::memcmp(a, b, n) == 0;
}

inline bool EqualFor(const void* a, const void* b, std::size_t n, unsigned cpu) {
    if (n < 256 || !cpu)
        return !n || std::memcmp(a, b, n) == 0;
    if (cpu == 2)
        return Avx2(static_cast<const unsigned char*>(a), static_cast<const unsigned char*>(b), n);
    return Sse2(static_cast<const unsigned char*>(a), static_cast<const unsigned char*>(b), n);
}

inline bool Equal(const void* a, const void* b, std::size_t n) {
    return EqualFor(a, b, n, features);
}

}
