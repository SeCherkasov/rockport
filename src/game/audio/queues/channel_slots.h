#pragma once

namespace nfs::audio {

// Selection and retirement of the sixteen pending channel slots.
class AudioChannelSlots final {
public:
    static unsigned SetClockOffset(unsigned offset);
    static int SelectBest(void* keys, unsigned channel);
    static int PickEntry(int slot);
    static int AssignedSlot(unsigned channel);
    static void Release(int slot);
    static void ReleaseBefore(int slot);
private:
    typedef unsigned Word __attribute__((may_alias));
    struct SelectionFrame;
    static int SelectIncoming(volatile Word* input, SelectionFrame* frame);
    static void ReleaseBeforeIncoming(volatile Word* input);
};

} // namespace nfs::audio
