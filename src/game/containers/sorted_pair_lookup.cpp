#include "game/containers/sorted_pair_lookup.h"
#include <cstdint>

namespace nfs::containers {
namespace {

unsigned Address(const void* value) {
    return reinterpret_cast<unsigned>(value);
}

SortedKeyPair* PairAt(unsigned address) {
    return reinterpret_cast<SortedKeyPair*>(address);
}

}  // namespace

SortedKeyPair* SortedPairLookup::LowerBound(const void* begin, const void* end,
                                           const unsigned* wanted) {
    unsigned first = Address(begin);
    int count = static_cast<std::int32_t>(Address(end) - first) >> 3;
    if (count > 0) {
        const unsigned key = *static_cast<const volatile unsigned*>(wanted);
        do {
            const int half = count / 2;
            if (PairAt(first + static_cast<unsigned>(half) * 8u)->key < key) {
                first += (static_cast<unsigned>(half) + 1u) * 8u;
                count -= half + 1;
            } else {
                count = half;
            }
        } while (count > 0);
    }
    return PairAt(first);
}

unsigned NFS_THISCALL SortedPairLookup::FollowingValue(
    const SortedPairTable* table, unsigned key) {
    const unsigned wanted[2] = {key, 0u};
    SortedKeyPair* const first = table->first;
    SortedKeyPair* const last = PairAt(Address(first) + table->count * 8u);
    SortedKeyPair* const found = LowerBound(first, last, wanted);
    return Address(found) >= Address(last) ? 0u : found->value;
}

int NFS_THISCALL SortedPairLookup::FollowingIndex(
    const SortedPairTable* table, unsigned key) {
    const unsigned wanted[2] = {key, 0u};
    SortedKeyPair* const first = table->first;
    SortedKeyPair* const last = PairAt(Address(first) + table->count * 8u);
    SortedKeyPair* const found = LowerBound(first, last, wanted);
    if (Address(found) >= Address(last)) {
        return -1;
    }
    return static_cast<std::int32_t>(Address(found) - Address(first)) >> 3;
}

}  // namespace nfs::containers
