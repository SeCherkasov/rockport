#pragma once

#include "game/math/vectors/vector_constants.h"

namespace nfs::math {

// The comparison harness supplies the stock image, rather than linking the
// native owner. Both branches must keep the address usable as an asm immediate.
template <std::size_t Axis>
inline constexpr auto zeroVectorOperandAddress = [] {
    static_assert(Axis < 3);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &vectorConstants.zeroVector[Axis];
#else
    return 0x008a2fb4u + offsetof(VectorConstants, zeroVector) + Axis * sizeof(float);
#endif
}();

// The legacy ABI can carry the address without specifying a pointee type.
[[gnu::always_inline]] inline unsigned ZeroVectorAddressWord() {
    static_assert(sizeof(unsigned) == sizeof(void*));
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(zeroVectorOperandAddress<0>);
#else
    return zeroVectorOperandAddress<0>;
#endif
}

template <std::size_t Index>
inline constexpr auto zeroWordOperandAddress = [] {
    static_assert(Index < 4);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &vectorConstants.zeroWords[Index];
#else
    return 0x008a2fb4u + offsetof(VectorConstants, zeroWords) + Index * sizeof(std::uint32_t);
#endif
}();

template <std::size_t Axis>
[[gnu::always_inline]] inline const float& ZeroVectorOperand() {
    return *reinterpret_cast<const float*>(zeroVectorOperandAddress<Axis>);
}

template <std::size_t Index>
[[gnu::always_inline]] inline const std::uint32_t& ZeroWordOperand() {
    return *reinterpret_cast<const std::uint32_t*>(zeroWordOperandAddress<Index>);
}

template <std::size_t Axis>
[[gnu::always_inline]] inline std::uint32_t ReadZeroVectorOperandBits() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return vectorConstants.ReadZeroVectorBits(Axis);
#else
    return *reinterpret_cast<const volatile std::uint32_t*>(zeroVectorOperandAddress<Axis>);
#endif
}

} // namespace nfs::math
