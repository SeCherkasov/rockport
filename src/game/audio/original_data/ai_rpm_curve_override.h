#pragma once

#include "game/audio/original_data/objects.h"

namespace nfs::copy {

struct AiRpmCurveOverrideStorage {
    uint32_t enabledWord;
    uint8_t unk_04[4];
};
static_assert(sizeof(AiRpmCurveOverrideStorage) == sizeof(Bss_009B089C));
static_assert(offsetof(AiRpmCurveOverrideStorage, enabledWord) == 0);

extern AiRpmCurveOverrideStorage alternateAiRpmCurveOverride __asm__("alternateAiRpmCurveOverride");

namespace raw {
extern unsigned char alternateAiRpmCurveOverride[] __asm__("alternateAiRpmCurveOverride");
}  // namespace raw

namespace at {
inline constexpr unsigned alternateAiRpmCurveOverride = 0x009B089Cu;
}  // namespace at
}  // namespace nfs::copy
