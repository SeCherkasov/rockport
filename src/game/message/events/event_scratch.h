#pragma once

namespace nfs::message {

// Event dispatch and its callbacks share the same 25-word context. Some
// callbacks receive its raw address and can read or replace words in place.
struct EventScratch {
    enum class Slot : unsigned {
        PositionX = 0, PositionY, PositionZ, PositionW,
        SecondQuad0 = 4, SecondQuad1, SecondQuad2, SecondQuad3,
        ThirdQuad0 = 8, ThirdQuad1, ThirdQuad2, ThirdQuad3,
        FourthQuad0 = 12, FourthQuad1, FourthQuad2, FourthQuad3,
        Trigger = 16,
        TriggerPayload = 17,
        SourceKey = 18,
        AuxiliaryKey = 21,
        SequencerOwnerWord = 22,
        SequencerSlot = 23,
        SequencerState = 24,
    };

    static constexpr unsigned kWordCount = 25;
    unsigned words[kWordCount];

    static unsigned* Words();
    static unsigned& Word(Slot slot) { return Words()[static_cast<unsigned>(slot)]; }

    // Naked dispatch entries load the end into EDI as an immediate.
    static constexpr auto EndImmediate();

private:
    static constexpr unsigned kComparisonAddress = 0x0091f170u;
};
static_assert(sizeof(EventScratch) == 0x64);

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) extern EventScratch eventScratch;
#endif
}  // namespace detail

inline unsigned* EventScratch::Words() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::eventScratch.words;
#else
    return reinterpret_cast<unsigned*>(kComparisonAddress);
#endif
}

constexpr auto EventScratch::EndImmediate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::eventScratch.words + kWordCount;
#else
    return kComparisonAddress + sizeof(EventScratch);
#endif
}

template <EventScratch::Slot Slot>
struct EventScratchLocation {
    [[gnu::always_inline]] static inline unsigned Address() {
        return reinterpret_cast<unsigned>(&EventScratch::Word(Slot));
    }
};

}  // namespace nfs::message
