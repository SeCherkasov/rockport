#pragma once
#include <cstddef>
namespace nfs::race {
struct __attribute__((may_alias)) RaceLengths {
    float segments[18];
    float total;
    float excludingLast;
    float excludingFirst;
};
static_assert(sizeof(RaceLengths) == 0x54);
static_assert(offsetof(RaceLengths, total) == 0x48);
static_assert(offsetof(RaceLengths, excludingLast) == 0x4c);
static_assert(offsetof(RaceLengths, excludingFirst) == 0x50);
} // namespace nfs::race
