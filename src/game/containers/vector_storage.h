#pragma once

#include <cstddef>

namespace nfs::containers {
// The three-pointer storage embedded in the legacy vector instantiations.
// Any allocator state belongs to the containing object.
struct __attribute__((may_alias)) VectorStorage {
    void* first;
    void* last;
    void* end;

    // elementShift is the proven log2 stride of the calling instantiation.
    void Release(unsigned elementShift, const char* tag);

    // Accumulate a signed element distance in a raw DWORD count. Addresses
    // subtract modulo 2^32, then SAR rounds negative distances downward.
    // elementShift is the proven log2 stride (2, 3 or 4) of the range.
    static unsigned* AccumulateElementCount(
        const void* first, const void* last, unsigned* total,
        unsigned elementShift);
};
static_assert(sizeof(VectorStorage) == 12);
static_assert(offsetof(VectorStorage, first) == 0);
static_assert(offsetof(VectorStorage, last) == 4);
static_assert(offsetof(VectorStorage, end) == 8);
}  // namespace nfs::containers
