#pragma once

#include <cstddef>

namespace nfs::render {

// 4FF190 reads two words; 50C160 initializes the same prefix at Emitter+8.
struct EmissionTimer {
    int Advance(unsigned elapsedBits, void* owner, float* leftover);

    int state;
    float remainingSeconds;

private:
    enum State : int { Initial = 1, Delay, Emitting, Rest, Continuous, Finished };
};

static_assert(offsetof(EmissionTimer, state) == 0);
static_assert(offsetof(EmissionTimer, remainingSeconds) == 4);
static_assert(sizeof(EmissionTimer) == 8);

}  // namespace nfs::render
