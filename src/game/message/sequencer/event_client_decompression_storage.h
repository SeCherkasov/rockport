#pragma once

#include "game/containers/pair_array.h"

namespace nfs::message {

struct EventClientDecompressionStorage {
    static constexpr unsigned kClientCapacity = 2296;
    static constexpr unsigned kClientWords = kClientCapacity * 2;
    static constexpr unsigned kBetweenWords = 20;
    static constexpr unsigned kRingWords = 32;

    array::pairs::PairVec clients;
    // Signed ring slots can go back into the last 11 client words. Keep both
    // views in one array: every shared word is the same stored value.
    unsigned words[kClientWords + kBetweenWords + kRingWords];

    void EnsureClientRoom();
    void ReleaseClientOverflow();
};
static_assert(offsetof(EventClientDecompressionStorage, clients) == 0);
static_assert(offsetof(EventClientDecompressionStorage, words) == 0x10);
static_assert(offsetof(EventClientDecompressionStorage, words) +
    (EventClientDecompressionStorage::kClientWords +
     EventClientDecompressionStorage::kBetweenWords) * sizeof(unsigned) == 0x4820);
static_assert(sizeof(EventClientDecompressionStorage) == 0x48a0);
static_assert(alignof(EventClientDecompressionStorage) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern EventClientDecompressionStorage eventClientDecompressionStorage;
}
#endif

inline array::pairs::PairVec& EventClientRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::eventClientDecompressionStorage.clients;
#else
    return *reinterpret_cast<array::pairs::PairVec*>(0x00920ea8u);
#endif
}

inline unsigned* DecompressionRingWords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    using Storage = EventClientDecompressionStorage;
    return detail::eventClientDecompressionStorage.words +
        Storage::kClientWords + Storage::kBetweenWords;
#else
    return reinterpret_cast<unsigned*>(0x009256c8u);
#endif
}

template <unsigned Offset = 0>
struct EventClientRegistryLocation {
    static unsigned Address() {
        return reinterpret_cast<unsigned>(&EventClientRegistry()) + Offset;
    }
};
inline constexpr EventClientRegistryLocation<> kEventClientRegistryHeader;
inline constexpr EventClientRegistryLocation<offsetof(array::pairs::PairVec, data)>
    kEventClientRegistryData;
inline constexpr EventClientRegistryLocation<offsetof(array::pairs::PairVec, count)>
    kEventClientRegistryCount;

}  // namespace nfs::message
