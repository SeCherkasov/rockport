#pragma once

#include <cstddef>

namespace nfs::frontend {
struct FEJoyPad {
    union { unsigned previousMask; unsigned field_0; };
    union { unsigned currentMask; unsigned field_4; };
    unsigned counters[32];

    void Reset();
    void Advance(unsigned mask, unsigned step);
    int HasInput() const;
    int WasPressed(unsigned mask) const;
    int IsHeld(unsigned mask) const;
    int WasReleased(unsigned mask) const;
    unsigned SmallestCounter(unsigned mask) const;
    void DecayCounters(unsigned mask, unsigned amount);
};

static_assert(sizeof(FEJoyPad) == 0x88);
static_assert(offsetof(FEJoyPad, previousMask) == 0);
static_assert(offsetof(FEJoyPad, currentMask) == 4);
static_assert(offsetof(FEJoyPad, counters) == 8);
}  // namespace nfs::frontend
