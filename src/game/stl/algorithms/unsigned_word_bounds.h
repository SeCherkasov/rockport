#pragma once

#include <bit>
#include <cstdint>

namespace nfs::stl {

// Packed ranges use the original wrapped DWORD addresses. The native search
// derives its signed element count from their byte distance.
inline unsigned* UnsignedWordEnd(unsigned* first, unsigned count) {
    return reinterpret_cast<unsigned*>(
        reinterpret_cast<std::uintptr_t>(first) + count * 4u);
}

namespace detail {
inline int UnsignedWordCount(const unsigned* first, const unsigned* past) {
    const auto bytes = reinterpret_cast<std::uintptr_t>(past) -
                       reinterpret_cast<std::uintptr_t>(first);
    return std::bit_cast<std::intptr_t>(bytes) >> 2;
}

inline unsigned* SearchUnsignedWords(unsigned* first, int count, unsigned wanted) {
    while (count > 0) {
        const int half = count / 2;
        const auto* const middle = UnsignedWordEnd(first, static_cast<unsigned>(half));
        if (*static_cast<const volatile unsigned*>(middle) < wanted) {
            first = UnsignedWordEnd(first, static_cast<unsigned>(half) + 1u);
            count -= half + 1;
        } else {
            count = half;
        }
    }
    return first;
}
}  // namespace detail

inline unsigned* UnsignedWordLowerBound(unsigned* first, unsigned* past, unsigned wanted) {
    return detail::SearchUnsignedWords(first, detail::UnsignedWordCount(first, past), wanted);
}

inline unsigned* UnsignedWordLowerBound(unsigned* first, unsigned* past,
                                       const volatile unsigned* wanted) {
    const int count = detail::UnsignedWordCount(first, past);
    // 63FF30 does not dereference the key on an empty or reversed range.
    if (count <= 0) return first;
    return detail::SearchUnsignedWords(first, count, *wanted);
}

}  // namespace nfs::stl
