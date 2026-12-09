#include "game/frontend/input/joy_pad.h"

namespace nfs::frontend {
void FEJoyPad::Reset() {
    auto* const fields = static_cast<volatile FEJoyPad*>(this);
    fields->currentMask = 0;
    fields->previousMask = 0;
    for (unsigned bit = 0; bit < 32; ++bit) {
        fields->counters[bit] = 0;
    }
}

void FEJoyPad::Advance(unsigned mask, unsigned step) {
    auto* const fields = static_cast<volatile FEJoyPad*>(this);
    const unsigned previous = fields->currentMask;
    fields->currentMask = mask;
    fields->previousMask = previous;
    for (unsigned bit = 0; bit < 32; ++bit) {
        const unsigned selected = 1u << bit;
        if ((fields->currentMask & selected) != 0) {
            if ((fields->previousMask & selected) != 0) {
                fields->counters[bit] = fields->counters[bit] + step;
            } else {
                fields->counters[bit] = 0;
            }
        }
    }
}

int FEJoyPad::HasInput() const {
    auto* const fields = static_cast<const volatile FEJoyPad*>(this);
    const unsigned current = fields->currentMask;
    const unsigned previous = fields->previousMask;
    return (current | previous) != 0 ? 1 : 0;
}

int FEJoyPad::WasPressed(unsigned mask) const {
    auto* const fields = static_cast<const volatile FEJoyPad*>(this);
    if ((fields->currentMask & mask) != mask) {
        return 0;
    }
    return (fields->previousMask & mask) != mask ? 1 : 0;
}

int FEJoyPad::IsHeld(unsigned mask) const {
    auto* const fields = static_cast<const volatile FEJoyPad*>(this);
    if ((fields->currentMask & mask) != mask) {
        return 0;
    }
    return (fields->previousMask & mask) == mask ? 1 : 0;
}

int FEJoyPad::WasReleased(unsigned mask) const {
    auto* const fields = static_cast<const volatile FEJoyPad*>(this);
    if ((fields->currentMask & mask) == mask) {
        return 0;
    }
    return (fields->previousMask & mask) == mask ? 1 : 0;
}

unsigned FEJoyPad::SmallestCounter(unsigned mask) const {
    auto* const fields = static_cast<const volatile FEJoyPad*>(this);
    unsigned smallest = 0xffffffffu;
    for (unsigned bit = 0; bit < 32; ++bit) {
        if ((mask & (1u << bit)) != 0) {
            const unsigned counter = fields->counters[bit];
            if (smallest >= counter) {
                smallest = counter;
            }
        }
    }
    return smallest;
}

void FEJoyPad::DecayCounters(unsigned mask, unsigned amount) {
    auto* const fields = static_cast<volatile FEJoyPad*>(this);
    for (unsigned bit = 0; bit < 32; ++bit) {
        if ((mask & (1u << bit)) != 0) {
            const unsigned counter = fields->counters[bit];
            fields->counters[bit] = counter > amount ? counter - amount : 0;
        }
    }
}
}  // namespace nfs::frontend
