#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::containers {

struct __attribute__((may_alias)) SortedKeyPair {
    volatile unsigned key;
    volatile unsigned value;
};

struct __attribute__((may_alias)) SortedPairTable {
    SortedKeyPair* volatile first;
    unsigned unk_04;
    volatile unsigned count;
};

static_assert(sizeof(SortedKeyPair) == 8);
static_assert(offsetof(SortedPairTable, first) == 0);
static_assert(offsetof(SortedPairTable, count) == 8);
static_assert(sizeof(SortedPairTable) == 12);

class SortedPairLookup {
public:
    static SortedKeyPair* LowerBound(const void* first, const void* last,
                                     const unsigned* wanted);
    static void* LowerBoundTo(void* result, const void* first, const void* last,
                              const void* wanted);
    static void* UpperBoundTo(void* result, const void* first, const void* last,
                              const void* wanted);
    // These queries answer the lower-bound entry, including a greater key.
    static unsigned NFS_THISCALL FollowingValue(const SortedPairTable* table,
                                                unsigned key);
    static int NFS_THISCALL FollowingIndex(const SortedPairTable* table,
                                          unsigned key);
};

}  // namespace nfs::containers
