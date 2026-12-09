#pragma once

#include "core/opaque.h"

#include <cstddef>

namespace nfs::audio::message_bank_queue {

using KeyHalf = unsigned short __attribute__((may_alias));

struct PendingPair {
    volatile unsigned word;
    volatile unsigned repeats;

    volatile KeyHalf& Key() {
        return *reinterpret_cast<volatile KeyHalf*>(&word);
    }
};

struct CachedPair {
    void* volatile payload;
    volatile unsigned route;
};

inline constexpr unsigned kChannelCount = 8;

struct QueueStorage {
    PendingPair pending[kChannelCount];
    CachedPair cache[kChannelCount];
    volatile unsigned liveCounts[kChannelCount];
    volatile int assignedRows[kChannelCount];
};

static_assert(sizeof(unsigned) == 4 && sizeof(int) == 4 && sizeof(void*) == 4);
static_assert(sizeof(KeyHalf) == 2);
static_assert(sizeof(PendingPair) == 8 && offsetof(PendingPair, repeats) == 4);
static_assert(sizeof(CachedPair) == 8 && offsetof(CachedPair, route) == 4);
static_assert(offsetof(QueueStorage, pending) == 0);
static_assert(offsetof(QueueStorage, cache) == 0x40);
static_assert(offsetof(QueueStorage, liveCounts) == 0x80);
static_assert(offsetof(QueueStorage, assignedRows) == 0xa0);
static_assert(sizeof(QueueStorage) == 0xc0);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) extern QueueStorage messageBankQueue;
#endif

inline QueueStorage& Storage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return messageBankQueue;
#else
    return *reinterpret_cast<QueueStorage*>(0x009c2a20u);
#endif
}

inline PendingPair* PendingPairs() { return ::nfs::Opaque(&Storage().pending[0]); }
inline CachedPair* CachedPairs() { return ::nfs::Opaque(&Storage().cache[0]); }

inline unsigned PendingAddress(unsigned channel) {
    // The two raw entries borrow an unchecked index; keep native 32-bit
    // address arithmetic there. Their live counterparts use channels 0..7.
    return reinterpret_cast<unsigned>(PendingPairs()) + channel * sizeof(PendingPair);
}

} // namespace nfs::audio::message_bank_queue
