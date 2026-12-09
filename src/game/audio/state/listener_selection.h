#pragma once

namespace nfs::audio {

// Borrowed native owners of the two player sound slots (original +0x34).
struct ListenerSelectionTarget {
    const float* position;
    void* object;
};
struct ListenerSelectionSource {
    // The original has exactly two scratch slots: a live count in [0, 2].
    const volatile int* count;
    const float (*points)[4];
    const float (*alternatePoints)[4];
    ListenerSelectionTarget* const volatile* targets;
};

// 0x004B0790. A zero count leaves chosen untouched. Every measured distance
// is stored to binary32 before the next count read and the final comparisons.
const ListenerSelectionTarget* PickBetterListener(
    const float* subject, unsigned char alternate, int* chosen,
    const ListenerSelectionSource& source);

} // namespace nfs::audio
