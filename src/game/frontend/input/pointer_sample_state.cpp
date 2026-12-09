#include "game/frontend/input/pointer_sample_state.h"

namespace nfs::frontend {
namespace {
using Byte = unsigned char;

Byte LowFlags(const volatile unsigned short& flags) {
    return *reinterpret_cast<const volatile Byte*>(&flags);
}
}  // namespace

void PointerSampleState::PublishAxes(const volatile SampleWord* sample) {
    auto* const fields = static_cast<volatile PointerSampleState*>(this);
    bool changed = static_cast<int>(sample[0]) != fields->across;
    if (!changed) {
        changed = static_cast<int>(sample[1]) != fields->down;
    }
    fields->moved = changed ? 1u : 0u;
    // A sample may alias this record: reload each axis after earlier writes.
    fields->across = static_cast<int>(sample[0]);
    fields->down = static_cast<int>(sample[1]);
    fields->wheel = static_cast<int>(sample[2]);
}

void PointerSampleState::UpdateHeldTime(unsigned index, Byte bit, unsigned elapsed) {
    auto* const fields = static_cast<volatile PointerSampleState*>(this);
    if ((LowFlags(fields->previousFlags) & bit) != 0u) {
        // Native DWORD ADD wraps; signed C++ overflow must not replace it.
        const unsigned held = fields->heldTimes[index];
        fields->heldTimes[index] = held + elapsed;
    } else {
        fields->heldTimes[index] = 0u;
    }
}

void PointerSampleState::UpdateBorrowed(PointerSamplePacket& packet) {
    const volatile SampleWord* const sample = packet.sample;
    PublishAxes(sample);
    auto* const fields = static_cast<volatile PointerSampleState*>(this);
    fields->previousFlags = fields->currentFlags;
    const unsigned short flags = static_cast<unsigned short>(sample[3]);
    // Native 0x5B0221 reads the original S+8 after the sample flags and before
    // publishing currentFlags. Earlier record writes can alias that word.
    const unsigned heldElapsed = static_cast<unsigned>(packet.elapsed);
    fields->currentFlags = flags;
    if ((flags & 1u) != 0u) {
        UpdateHeldTime(0u, 1u, heldElapsed);
    }
    if ((LowFlags(fields->currentFlags) & 2u) != 0u) {
        UpdateHeldTime(1u, 2u, heldElapsed);
    }
    if ((LowFlags(fields->currentFlags) & 4u) != 0u) {
        UpdateHeldTime(2u, 4u, heldElapsed);
    }
}
}  // namespace nfs::frontend
