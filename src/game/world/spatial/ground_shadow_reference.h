#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::copy {

// Reference plane published by the ambient shadow pass.
struct GroundShadowReference {
    float originX;
    float originY;
    float originZ;
    std::uint8_t unk_0C[4];
    float normalX;
    float normalY;
    float normalZ;
    std::uint8_t unk_1C[4];
};
static_assert(offsetof(GroundShadowReference, originX) == 0x00);
static_assert(offsetof(GroundShadowReference, originY) == 0x04);
static_assert(offsetof(GroundShadowReference, originZ) == 0x08);
static_assert(offsetof(GroundShadowReference, normalX) == 0x10);
static_assert(offsetof(GroundShadowReference, normalY) == 0x14);
static_assert(offsetof(GroundShadowReference, normalZ) == 0x18);
static_assert(sizeof(GroundShadowReference) == 0x20);

extern GroundShadowReference groundShadowReference __asm__("groundShadowReference");

namespace raw {
extern unsigned char groundShadowReference[] __asm__("groundShadowReference");
}

namespace at {
inline constexpr unsigned groundShadowReference = 0x009B0C60u;
}

}  // namespace nfs::copy
