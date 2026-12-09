#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>

namespace nfs::car {

union __attribute__((may_alias)) ClutchTimeWord {
    volatile float value;
    volatile unsigned bits;
};

// Proven twelve-byte state prefix used by Engage6919C0 and Update691A10.
// The enclosing allocation and any remaining fields are not established here.
struct __attribute__((may_alias)) Clutch {
    volatile unsigned mode;
    ClutchTimeWord remainingTime;
    ClutchTimeWord duration;

    unsigned Engage(const volatile ClutchTimeWord& originalDuration,
                    unsigned incomingReply);
    static unsigned NFS_THISCALL EngageEntry(void*, float duration);

    math::Calculation Update(unsigned stepBits);
    static math::Calculation NFS_THISCALL UpdateEntry(void*, unsigned stepBits);

private:
    void Advance(unsigned stepBits);
    math::Calculation Scale() const;
};

static_assert(sizeof(ClutchTimeWord) == 4);
static_assert(offsetof(Clutch, mode) == 0);
static_assert(offsetof(Clutch, remainingTime) == 4);
static_assert(offsetof(Clutch, duration) == 8);

}  // namespace nfs::car
