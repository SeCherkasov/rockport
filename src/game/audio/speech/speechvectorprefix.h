#pragma once
#include <cstddef>
#include <cstdint>

namespace nfs::audio {
// Original 0x00712040 uses +4/+8 as the used pointer span; 0x0070B020
// frees through +0xC. These are pointer values, not validated bounds.
struct SpeechWordVectorPrefix {
    std::uint32_t unk_00;
    void** first;
    void** last;
    void** end;
};
// 0x00713950 writes the descriptor at +0 and clears +8/+C/+10;
// 0x007139A0 passes the inner vector at +4 without touching its unknown word.
struct SpeechVectorOwnerPrefix {
    void* field_00;
    SpeechWordVectorPrefix vector_04;
};
// Preserve the original DWORD SUB and signed SAR independently of whether
// two pointer values belong to the same allocation.
inline int SpeechSignedByteSpan(const void* last, const void* first) {
    const unsigned bits = reinterpret_cast<unsigned>(last) -
                          reinterpret_cast<unsigned>(first);
    int span;
    __builtin_memcpy(&span, &bits, 4);
    return span;
}

inline unsigned SpeechWholeWordBytes(const void* last, const void* first) {
    return static_cast<unsigned>(SpeechSignedByteSpan(last, first) >> 2) << 2;
}

inline void** SpeechNextWord(void** value) {
    return reinterpret_cast<void**>(reinterpret_cast<unsigned>(value) + 4u);
}

inline void** SpeechPreviousWord(void** value) {
    return reinterpret_cast<void**>(reinterpret_cast<unsigned>(value) - 4u);
}

inline SpeechWordVectorPrefix& SpeechVectorAtFirst(void* firstSlot) {
    const unsigned address = reinterpret_cast<unsigned>(firstSlot) - 4u;
    return *reinterpret_cast<SpeechWordVectorPrefix*>(address);
}

static_assert(sizeof(SpeechWordVectorPrefix) == 0x10);
static_assert(offsetof(SpeechWordVectorPrefix, first) == 4);
static_assert(offsetof(SpeechWordVectorPrefix, last) == 8);
static_assert(offsetof(SpeechWordVectorPrefix, end) == 0xC);
static_assert(sizeof(SpeechVectorOwnerPrefix) == 0x14);
static_assert(offsetof(SpeechVectorOwnerPrefix, vector_04) == 4);
}  // namespace nfs::audio
