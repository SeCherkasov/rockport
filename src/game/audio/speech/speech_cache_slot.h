#pragma once

#include <cstddef>
#include <cstdint>

#include "game/audio/speech/speech_cache.h"

namespace nfs::audio {

// 705980 compares both key words and reads the probe span at +0C.
// 708B70/708D80 write all four words; entry==slot is the empty marker.
struct __attribute__((packed)) SpeechCacheSlot {
    std::uint32_t key_0;
    std::uint32_t key_1;
    void* entry;
    std::uint32_t probe_span;
};

static_assert(sizeof(void*) == 4);
static_assert(sizeof(SpeechCacheSlot) == 0x10);
static_assert(offsetof(SpeechCacheSlot, key_0) == 0x00);
static_assert(offsetof(SpeechCacheSlot, key_1) == 0x04);
static_assert(offsetof(SpeechCacheSlot, entry) == 0x08);
static_assert(offsetof(SpeechCacheSlot, probe_span) == 0x0c);

// Preserve unchecked x86 address arithmetic, independently of allocation size.
inline SpeechCacheSlot* SpeechCacheSlotBytes(const void* base, unsigned offset) {
    const auto address = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(base));
    return reinterpret_cast<SpeechCacheSlot*>(address + offset);
}

inline SpeechCacheSlot* SpeechCacheSlotAt(const void* base, unsigned index) {
    return SpeechCacheSlotBytes(base, index << 4);
}

inline Speech_Cache* SpeechCacheFromTable(void* table) {
    const auto address = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(table));
    return reinterpret_cast<Speech_Cache*>(address - 0x1cu);
}

}  // namespace nfs::audio
