#pragma once

#include <cstddef>

namespace nfs::containers {
struct __attribute__((may_alias)) PairWords {
    volatile unsigned first;
    volatile unsigned second;

    void InitializeFrom(const void* firstWord, const void* secondWord);
};
static_assert(sizeof(PairWords) == 8);
static_assert(offsetof(PairWords, first) == 0);
static_assert(offsetof(PairWords, second) == 4);

// Transfers raw two-word records without combining their alias-sensitive loads.
class PairRange {
public:
    // Signed pair distance from last to first, retaining 32-bit wrap and SAR.
    static int Distance(const void* first, const void* last);
    static void* CopyForward(const void* first, const void* last,
                             void* destination);
    static void* CopyForwardUnchecked(const void* first, const void* last,
                                      void* destination);
    static void* MoveBackward(const void* first, const void* last,
                              void* destinationEnd);
    static void* CopyExceptKey(const void* first, const void* last,
                                void* destination, const unsigned* wanted);
    static void* Fill(void* first, void* last, const void* value);
    static void* FillCount(void* destination, unsigned count, const void* value);
};
}  // namespace nfs::containers
