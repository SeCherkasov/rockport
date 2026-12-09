#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::math {

// 0x0046F7C1 reads the signed count; 0x0046F7D2/0x0046F870 read
// the pointer. Neither this header nor the count bounds its pointee.
struct CurveGraphPrefix {
    const float* points;
    int32_t count;
};

static_assert(offsetof(CurveGraphPrefix, points) == 0);
static_assert(offsetof(CurveGraphPrefix, count) == sizeof(void*));
static_assert(sizeof(CurveGraphPrefix) == 2 * sizeof(void*));

// The original uses a wrapping DWORD address (base + index*8 + offset).
// Keep it unchecked: a signed count is not a point-array capacity proof.
inline const float* CurvePointWord(const float* points, unsigned index,
                                   unsigned offset) {
    return reinterpret_cast<const float*>(reinterpret_cast<std::uintptr_t>(points) +
                                          index * 8u + offset);
}

}  // namespace nfs::math
