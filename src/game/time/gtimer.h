#pragma once

#include <cstddef>
#include "game/math/calculation.h"

namespace nfs::time {
// Borrowed timer storage may be embedded in a racer or another game object.
struct __attribute__((may_alias)) Timer {
    float startedAt;
    float accumulated;
    unsigned char running;

    math::Calculation Elapsed() const;
    void Stop();
};
static_assert(sizeof(Timer) == 0x0c);
static_assert(offsetof(Timer, startedAt) == 0);
static_assert(offsetof(Timer, accumulated) == 4);
static_assert(offsetof(Timer, running) == 8);
using GTimer = Timer;
}  // namespace nfs::time
