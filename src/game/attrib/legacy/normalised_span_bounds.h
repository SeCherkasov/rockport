#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::attrib {

struct NormalisedSpanBounds {
    float components[3];
};

struct NegativeScaleSpanBounds {
    NormalisedSpanBounds bounds;
    std::uint32_t reserved;
};

static_assert(sizeof(NormalisedSpanBounds) == 0x0c);
static_assert(offsetof(NegativeScaleSpanBounds, reserved) == 0x0c);
static_assert(sizeof(NegativeScaleSpanBounds) == 0x10);

extern NormalisedSpanBounds positiveScaleSpanBounds __asm__("positiveScaleSpanBounds");
extern NegativeScaleSpanBounds negativeScaleSpanBounds __asm__("negativeScaleSpanBounds");

}  // namespace nfs::attrib
