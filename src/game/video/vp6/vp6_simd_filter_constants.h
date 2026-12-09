#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::video {

struct alignas(16) Vp6WordLanes {
    std::int16_t words[8];
};

struct alignas(16) Vp6ByteMask {
    std::uint64_t bytes;
    std::uint64_t reserved;
};

struct alignas(16) Vp6PredictionCoefficients {
    Vp6WordLanes rounding;
    Vp6WordLanes twoTap[8][2];
    Vp6WordLanes fourTap[8][4];

    const void* TwoTap(unsigned phase) const { return twoTap[phase]; }
    const void* FourTap(unsigned phase) const { return fourTap[phase]; }
};

struct alignas(16) Vp6SimdFilterConstants {
    Vp6WordLanes bandFlatnessScale;
    Vp6WordLanes bandRounding;
    Vp6WordLanes reservedBandLanes[4];
    Vp6WordLanes bandSignMask;
    Vp6WordLanes rowBlendRounding;
    Vp6WordLanes smoothingTotalWeight;
    Vp6WordLanes smoothingRounding;
    Vp6ByteMask smoothingEdgeThreshold;
    Vp6ByteMask smoothingStrengthBias;
    Vp6ByteMask smoothingMaximumWeight;
    Vp6ByteMask smoothingSignBias;
    Vp6ByteMask smoothingMode2Cap;
    std::uint64_t smoothingMode5Cap;
    std::uint16_t inverseTransformSeed[8];
    std::uint64_t reservedSeedTail;
    Vp6PredictionCoefficients mmxPrediction;
    Vp6WordLanes reservedBetweenBanks;
    Vp6ByteMask reconstructionSignBias;
    Vp6PredictionCoefficients sse2Prediction;
    Vp6ByteMask sse2ReconstructionSignBias;
};

static_assert(sizeof(Vp6WordLanes) == 16 && alignof(Vp6WordLanes) == 16);
static_assert(offsetof(Vp6PredictionCoefficients, twoTap) == 0x10);
static_assert(offsetof(Vp6PredictionCoefficients, fourTap) == 0x110);
static_assert(sizeof(Vp6PredictionCoefficients::twoTap[0]) == 0x20);
static_assert(sizeof(Vp6PredictionCoefficients::fourTap[0]) == 0x40);
static_assert(sizeof(Vp6PredictionCoefficients) == 0x310);
static_assert(offsetof(Vp6SimdFilterConstants, bandSignMask) == 0x60);
static_assert(offsetof(Vp6SimdFilterConstants, smoothingRounding) == 0x90);
static_assert(offsetof(Vp6SimdFilterConstants, inverseTransformSeed) == 0xf8);
static_assert(offsetof(Vp6SimdFilterConstants, mmxPrediction) == 0x110);
static_assert(offsetof(Vp6SimdFilterConstants, reconstructionSignBias) == 0x430);
static_assert(offsetof(Vp6SimdFilterConstants, sse2Prediction) == 0x440);
static_assert(offsetof(Vp6SimdFilterConstants, sse2ReconstructionSignBias) == 0x750);
static_assert(sizeof(Vp6SimdFilterConstants) == 0x760);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {

constexpr Vp6WordLanes RepeatVp6Word(std::int16_t word) {
    return {{word, word, word, word, word, word, word, word}};
}

constexpr Vp6PredictionCoefficients MakeVp6PredictionCoefficients() {
    constexpr std::int16_t fourTapWeights[8][4] = {
        { 0, 128,   0,  0},
        {-4, 118,  16, -2},
        {-7, 106,  34, -5},
        {-8,  90,  53, -7},
        {-8,  72,  72, -8},
        {-7,  53,  90, -8},
        {-5,  34, 106, -7},
        {-2,  16, 118, -4},
    };

    Vp6PredictionCoefficients coefficients{};
    coefficients.rounding = RepeatVp6Word(64);
    for (unsigned phase = 0; phase < 8; ++phase) {
        const auto right = static_cast<std::int16_t>(phase * 16);
        coefficients.twoTap[phase][0] = RepeatVp6Word(128 - right);
        coefficients.twoTap[phase][1] = RepeatVp6Word(right);
        for (unsigned tap = 0; tap < 4; ++tap) {
            coefficients.fourTap[phase][tap] =
                RepeatVp6Word(fourTapWeights[phase][tap]);
        }
    }
    return coefficients;
}

// Each SSE2 tap occupies one aligned 16-byte row, even when neighboring
// original-data objects are laid out in a different order by the linker.
inline constexpr Vp6SimdFilterConstants vp6SimdFilterConstants{
    RepeatVp6Word(3),
    RepeatVp6Word(4),
    {{{128, 128, 128, 128}}, {{64, 64, 64, 64}},
     {{3, 3, 3, 3}}, {{4, 4, 4, 4}}},
    RepeatVp6Word(1),
    RepeatVp6Word(2),
    RepeatVp6Word(128),
    RepeatVp6Word(64),
    {0x4040404040404040ULL, 0},
    {0x2020202020202020ULL, 0},
    {0x7f7f7f7f7f7f7f7fULL, 0},
    {0x8080808080808080ULL, 0},
    {0xdfdfdfdfdfdfdfdfULL, 0},
    0xe7e7e7e7e7e7e7e7ULL,
    {0xfb15, 0xec83, 0xd4db, 0xb505, 0x8e3a, 0x61f8, 0x31f1, 0},
    0,
    MakeVp6PredictionCoefficients(),
    {{1, 1, 1, 1, 128, 128, 128, 128}},
    {0x8080808080808080ULL, 0},
    MakeVp6PredictionCoefficients(),
    {0x8080808080808080ULL, 0},
};

}  // namespace detail
#endif

inline const Vp6SimdFilterConstants& SimdFilterConstants() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::vp6SimdFilterConstants;
#else
    return *reinterpret_cast<const Vp6SimdFilterConstants*>(0x0090b320u);
#endif
}

}  // namespace nfs::video
