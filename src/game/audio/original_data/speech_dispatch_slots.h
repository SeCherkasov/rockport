#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

struct SpeechDispatchInhibit {
    uint8_t enabled;
    uint8_t unk_01[3];
};
static_assert(sizeof(SpeechDispatchInhibit) == sizeof(Bss_00992244));
extern SpeechDispatchInhibit speechDispatchInhibit __asm__("speechDispatchInhibit");

extern NfsPtr publishedSpeechRegistry __asm__("publishedSpeechRegistry");

namespace raw {
extern unsigned char speechDispatchInhibit[] __asm__("speechDispatchInhibit");
extern unsigned char publishedSpeechRegistry[] __asm__("publishedSpeechRegistry");
}  // namespace raw

namespace at {
inline constexpr unsigned speechDispatchInhibit = 0x00992244u;
inline constexpr unsigned publishedSpeechRegistry = 0x0099225Cu;
}  // namespace at
}  // namespace nfs::copy
