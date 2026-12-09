#pragma once
#include <cstddef>

namespace nfs::race {
struct __attribute__((may_alias)) CatchUpSpeed {
    unsigned char unk_00[0x18];
    float speed;
};
struct __attribute__((may_alias)) CatchUpTuning {
    unsigned char unk_00[8];
    float scale;
    unsigned char unk_0c[0x22];
    unsigned char tier;
    unsigned char unk_2f;
    float perTier;
    unsigned char unk_34[0x28];
    float base;
    unsigned char unk_60[0x18];
    float spread;
    float reach;
};
static_assert(offsetof(CatchUpSpeed, speed) == 0x18);
static_assert(offsetof(CatchUpTuning, scale) == 8);
static_assert(offsetof(CatchUpTuning, tier) == 0x2e);
static_assert(offsetof(CatchUpTuning, perTier) == 0x30);
static_assert(offsetof(CatchUpTuning, base) == 0x5c);
static_assert(offsetof(CatchUpTuning, spread) == 0x78);
static_assert(offsetof(CatchUpTuning, reach) == 0x7c);
}  // namespace nfs::race
