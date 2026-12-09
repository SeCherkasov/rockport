#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>

namespace nfs::math {

struct VectorConstants {
    float zeroVector[3];
    std::uint32_t zeroWords[4];
    std::uint32_t identityQuaternion[4];
    std::uint32_t word_2c;
    unsigned char unk_30[12];
    std::uint32_t word_3c;
    unsigned char unk_40[12];
    std::uint32_t word_4c;
    unsigned char unk_50[36];

    std::uint32_t ZeroVectorBits(std::size_t axis) const {
        return std::bit_cast<std::uint32_t>(zeroVector[axis]);
    }

    // Some native entry points interleave these raw loads with volatile stores.
    std::uint32_t ReadZeroVectorBits(std::size_t axis) const {
        using AliasedWord = std::uint32_t __attribute__((may_alias));
        return *reinterpret_cast<const volatile AliasedWord*>(&zeroVector[axis]);
    }
    std::uint32_t ReadZeroWord(std::size_t index) const {
        return static_cast<const volatile std::uint32_t&>(zeroWords[index]);
    }
    std::uint32_t ReadIdentityQuaternionWord(std::size_t component) const {
        return static_cast<const volatile std::uint32_t&>(identityQuaternion[component]);
    }
};

static_assert(offsetof(VectorConstants, zeroWords) == 0xc);
static_assert(offsetof(VectorConstants, identityQuaternion) == 0x1c);
static_assert(offsetof(VectorConstants, word_2c) == 0x2c);
static_assert(offsetof(VectorConstants, word_3c) == 0x3c);
static_assert(offsetof(VectorConstants, word_4c) == 0x4c);
static_assert(sizeof(VectorConstants) == 0x74);

extern const VectorConstants vectorConstants __asm__("nfs_math_vector_constants");

} // namespace nfs::math
