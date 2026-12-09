#pragma once

#include <cstddef>

namespace nfs::world {

struct __attribute__((may_alias)) StreamedLinks {
    StreamedLinks* next;
    StreamedLinks* previous;
};
static_assert(sizeof(StreamedLinks) == 8);
static_assert(offsetof(StreamedLinks, previous) == 4);

namespace streamed_member_buckets {

inline constexpr unsigned Count = 9;
using HeadArray = StreamedLinks[Count];
using CountArray = unsigned[Count];
static_assert(sizeof(HeadArray) == 0x48);
static_assert(sizeof(CountArray) == 0x24);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern HeadArray heads;
extern CountArray enqueueCounts;
#endif

inline HeadArray& Heads() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return heads;
#else
    return *reinterpret_cast<HeadArray*>(0x009aa380u);
#endif
}

inline CountArray& EnqueueCounts() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return enqueueCounts;
#else
    return *reinterpret_cast<CountArray*>(0x009a3a88u);
#endif
}

// Native region queries take a bucket number without a bounds check.
inline unsigned HeadAddress(unsigned bucket) {
    return reinterpret_cast<unsigned>(Heads()) + bucket * sizeof(StreamedLinks);
}

}  // namespace streamed_member_buckets
}  // namespace nfs::world
