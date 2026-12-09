#include "game/containers/sorted_pair_lookup.h"
#include <cstdint>

namespace nfs::containers {
namespace {

using BoundWord = unsigned __attribute__((may_alias));

void* PublishBound(void* output, SortedKeyPair* found) {
    *static_cast<volatile BoundWord*>(output) = reinterpret_cast<unsigned>(found);
    return output;
}

SortedKeyPair* FindUpperBound(const void* begin, const void* end,
                             const void* wanted) {
    unsigned first = reinterpret_cast<unsigned>(begin);
    int count = static_cast<std::int32_t>(reinterpret_cast<unsigned>(end) - first) >> 3;
    if (count > 0) {
        const unsigned key = *static_cast<const volatile unsigned*>(wanted);
        do {
            const int half = count / 2;
            const unsigned middle = first + static_cast<unsigned>(half) * 8u;
            const auto* pair = reinterpret_cast<const SortedKeyPair*>(middle);
            if (key < pair->key) {
                count = half;
            } else {
                first = middle + 8u;
                count -= half + 1;
            }
        } while (count > 0);
    }
    return reinterpret_cast<SortedKeyPair*>(first);
}

}  // namespace

void* SortedPairLookup::LowerBoundTo(void* result, const void* first,
                                    const void* last, const void* wanted) {
    void* output = result;
    asm volatile("" : "+r"(output) : : "memory");
    SortedKeyPair* const found = LowerBound(
        first, last, static_cast<const unsigned*>(wanted));
    return PublishBound(output, found);
}

void* SortedPairLookup::UpperBoundTo(void* result, const void* first,
                                    const void* last, const void* wanted) {
    void* output = result;
    asm volatile("" : "+r"(output) : : "memory");
    SortedKeyPair* const found = FindUpperBound(first, last, wanted);
    return PublishBound(output, found);
}

}  // namespace nfs::containers
