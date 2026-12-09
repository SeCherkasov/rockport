#pragma once

#include <cstddef>

namespace nfs::math {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {

struct alignas(16) IdentityTransformStorage {
    unsigned char alignmentPrefix[8];
    float matrix[16];
};
static_assert(offsetof(IdentityTransformStorage, matrix) == 8);

// Keep the matrix at the original offset within a 16-byte block.
inline constexpr IdentityTransformStorage identityTransformStorage{{}, {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f,
}};
static_assert(sizeof(identityTransformStorage.matrix) == 0x40);

}  // namespace detail
#endif

inline const float* IdentityTransform() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::identityTransformStorage.matrix;
#else
    // Read the stock image when comparing the original and native bodies.
    return reinterpret_cast<const float*>(0x008a3028u);
#endif
}

using IdentityTransformWord = unsigned __attribute__((may_alias));

inline const IdentityTransformWord* IdentityTransformWords() {
    return reinterpret_cast<const IdentityTransformWord*>(IdentityTransform());
}

}  // namespace nfs::math
