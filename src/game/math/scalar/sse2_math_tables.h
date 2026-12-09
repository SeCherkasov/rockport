#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>

namespace nfs::math::sse2_tables {

struct alignas(16) WordLanes {
    std::uint64_t values[2];
};

struct alignas(16) DoubleLanes {
    double values[2];
};

struct ExpCoefficients {
    WordLanes exponentMask;
    WordLanes reductionIndexMask;
    WordLanes biasedExponent;
    DoubleLanes roundingBias;
    std::uint64_t reservedAfterBias[2];
    DoubleLanes inverseStep;
    DoubleLanes stepHigh;
    DoubleLanes stepLow;
    DoubleLanes polynomialLinear;
    DoubleLanes polynomialConstant;
    DoubleLanes powers[64];
    double one;
    std::uint64_t reservedBeforeInfinity[3];
    double infinity;
    double zero;
    double largestNormal;
    double smallestNormal;
    std::uint64_t reservedTail[2];
};

static_assert(alignof(ExpCoefficients) == 16);
static_assert(offsetof(ExpCoefficients, powers) == 0xa0);
static_assert(offsetof(ExpCoefficients, one) == 0x4a0);
static_assert(offsetof(ExpCoefficients, smallestNormal) == 0x4d8);
static_assert(sizeof(ExpCoefficients) == 0x4f0);

constexpr double DoubleFromBits(std::uint64_t word) {
    return std::bit_cast<double>(word);
}

// RoundUp at 0x007C9880 and RoundDown at 0x007C99D0 share the
// exponent extraction scheme, with separate original operand lanes.
struct RoundingOperands {
    DoubleLanes upStep;
    WordLanes upShiftBias;
    DoubleLanes upComparisonZero;
    WordLanes upExponentMask;
    double upSmallNegativeResult;
    std::uint64_t reserved;
    DoubleLanes downStep;
    WordLanes downShiftBias;
    DoubleLanes downSmallNegativeMask;
    DoubleLanes downComparisonZero;
    WordLanes downExponentMask;
};

static_assert(alignof(RoundingOperands) == 16);
static_assert(offsetof(RoundingOperands, downStep) == 0x50);
static_assert(sizeof(RoundingOperands) == 0xa0);

inline constexpr RoundingOperands kRoundingOperands{
    {{DoubleFromBits(0x3ff0000000000000ull), DoubleFromBits(0x3ff0000000000000ull)}},
    {{0x0000000000000433ull, 0x0000000000000433ull}},
    {{DoubleFromBits(0x0000000000000000ull), DoubleFromBits(0x0000000000000000ull)}},
    {{0x00000000000007ffull, 0x0000000000000000ull}},
    DoubleFromBits(0x8000000000000000ull),
    0x0000000000000000ull,
    {{DoubleFromBits(0x3ff0000000000000ull), DoubleFromBits(0x3ff0000000000000ull)}},
    {{0x0000000000000433ull, 0x0000000000000433ull}},
    {{DoubleFromBits(0xbff0000000000000ull), DoubleFromBits(0x4330000000000000ull)}},
    {{DoubleFromBits(0x8000000000000000ull), DoubleFromBits(0x8000000000000000ull)}},
    {{0x00000000000007ffull, 0x0000000000000000ull}},
};

// Exact SSE2 operands, including the exponent-free scale lane in each row.
inline constexpr ExpCoefficients kCoefficients{
    {{0xfff0000000000000ull, 0xfff0000000000000ull}},
    {{0x00000000ffffffc0ull, 0x00000000ffffffc0ull}},
    {{0x000000000000ffc0ull, 0x000000000000ffc0ull}},
    {{DoubleFromBits(0x4338000000000000ull), DoubleFromBits(0x4338000000000000ull)}},
    {0x3c30000000000000ull, 0x3c30000000000000ull},
    {{DoubleFromBits(0x40571547652b82feull), DoubleFromBits(0x40571547652b82feull)}},
    {{DoubleFromBits(0x3f862e42fefa0000ull), DoubleFromBits(0x3f862e42fefa0000ull)}},
    {{DoubleFromBits(0x3d1cf79abc9e3b3aull), DoubleFromBits(0x3d1cf79abc9e3b3aull)}},
    {{DoubleFromBits(0x3f811074b1d108e5ull), DoubleFromBits(0x3fc555555566a45aull)}},
    {{DoubleFromBits(0x3fa5555726eced80ull), DoubleFromBits(0x3fdfffffffffe17bull)}},
    {
        {{DoubleFromBits(0x0000000000000000ull), DoubleFromBits(0x0000000000000000ull)}},
        {{DoubleFromBits(0x3cad7bbf0e03754dull), DoubleFromBits(0x00002c9a3e778060ull)}},
        {{DoubleFromBits(0x3c8cd2523567f613ull), DoubleFromBits(0x000059b0d3158574ull)}},
        {{DoubleFromBits(0x3c60f74e61e6c861ull), DoubleFromBits(0x0000874518759bc8ull)}},
        {{DoubleFromBits(0x3c979aa65d837b6cull), DoubleFromBits(0x0000b5586cf9890full)}},
        {{DoubleFromBits(0x3c3ebe3d702f9cd1ull), DoubleFromBits(0x0000e3ec32d3d1a2ull)}},
        {{DoubleFromBits(0x3ca3516e1e63bcd8ull), DoubleFromBits(0x00011301d0125b50ull)}},
        {{DoubleFromBits(0x3ca4c55426f0387bull), DoubleFromBits(0x0001429aaea92ddfull)}},
        {{DoubleFromBits(0x3ca9515362523fb6ull), DoubleFromBits(0x000172b83c7d517aull)}},
        {{DoubleFromBits(0x3c8b898c3f1353bfull), DoubleFromBits(0x0001a35beb6fcb75ull)}},
        {{DoubleFromBits(0x3c9aecf73e3a2f5full), DoubleFromBits(0x0001d4873168b9aaull)}},
        {{DoubleFromBits(0x3c8a6f4144a6c38dull), DoubleFromBits(0x0002063b88628cd6ull)}},
        {{DoubleFromBits(0x3c968efde3a8a894ull), DoubleFromBits(0x0002387a6e756238ull)}},
        {{DoubleFromBits(0x3c80472b981fe7f2ull), DoubleFromBits(0x00026b4565e27cddull)}},
        {{DoubleFromBits(0x3c82f7e16d09ab31ull), DoubleFromBits(0x00029e9df51fdee1ull)}},
        {{DoubleFromBits(0x3c8b3782720c0ab3ull), DoubleFromBits(0x0002d285a6e4030bull)}},
        {{DoubleFromBits(0x3c834d754db0abb6ull), DoubleFromBits(0x000306fe0a31b715ull)}},
        {{DoubleFromBits(0x3c8fdd395dd3f84aull), DoubleFromBits(0x00033c08b26416ffull)}},
        {{DoubleFromBits(0x3ca12f8ccc187d29ull), DoubleFromBits(0x000371a7373aa9caull)}},
        {{DoubleFromBits(0x3ca7d229738b5e8bull), DoubleFromBits(0x0003a7db34e59ff6ull)}},
        {{DoubleFromBits(0x3c859f48a72a4c6dull), DoubleFromBits(0x0003dea64c123422ull)}},
        {{DoubleFromBits(0x3ca8b846259d9205ull), DoubleFromBits(0x0004160a21f72e29ull)}},
        {{DoubleFromBits(0x3c4363ed60c2ac12ull), DoubleFromBits(0x00044e086061892dull)}},
        {{DoubleFromBits(0x3c6ecce1daa10379ull), DoubleFromBits(0x000486a2b5c13cd0ull)}},
        {{DoubleFromBits(0x3c7690cebb7aafb0ull), DoubleFromBits(0x0004bfdad5362a27ull)}},
        {{DoubleFromBits(0x3ca083cc9b282a09ull), DoubleFromBits(0x0004f9b2769d2ca6ull)}},
        {{DoubleFromBits(0x3ca509b0c1aae707ull), DoubleFromBits(0x0005342b569d4f81ull)}},
        {{DoubleFromBits(0x3c93350518fdd78eull), DoubleFromBits(0x00056f4736b527daull)}},
        {{DoubleFromBits(0x3c9063e1e21c5409ull), DoubleFromBits(0x0005ab07dd485429ull)}},
        {{DoubleFromBits(0x3c9432e62b64c035ull), DoubleFromBits(0x0005e76f15ad2148ull)}},
        {{DoubleFromBits(0x3ca0128499f08c0aull), DoubleFromBits(0x0006247eb03a5584ull)}},
        {{DoubleFromBits(0x3c99f0870073dc06ull), DoubleFromBits(0x0006623882552224ull)}},
        {{DoubleFromBits(0x3c998d4d0da05571ull), DoubleFromBits(0x0006a09e667f3bccull)}},
        {{DoubleFromBits(0x3ca52bb986ce4786ull), DoubleFromBits(0x0006dfb23c651a2eull)}},
        {{DoubleFromBits(0x3ca32092206f0dabull), DoubleFromBits(0x00071f75e8ec5f73ull)}},
        {{DoubleFromBits(0x3ca061228e17a7a6ull), DoubleFromBits(0x00075feb564267c8ull)}},
        {{DoubleFromBits(0x3ca244ac461e9f86ull), DoubleFromBits(0x0007a11473eb0186ull)}},
        {{DoubleFromBits(0x3c65ebe1abd66c55ull), DoubleFromBits(0x0007e2f336cf4e62ull)}},
        {{DoubleFromBits(0x3c96fe9fbbff67d0ull), DoubleFromBits(0x00082589994cce12ull)}},
        {{DoubleFromBits(0x3c951f1414c801dfull), DoubleFromBits(0x000868d99b4492ecull)}},
        {{DoubleFromBits(0x3c8db72fc1f0eab4ull), DoubleFromBits(0x0008ace5422aa0dbull)}},
        {{DoubleFromBits(0x3c7bf68359f35f44ull), DoubleFromBits(0x0008f1ae99157736ull)}},
        {{DoubleFromBits(0x3ca360ba9c06283cull), DoubleFromBits(0x00093737b0cdc5e4ull)}},
        {{DoubleFromBits(0x3c95e8d120f962aaull), DoubleFromBits(0x00097d829fde4e4full)}},
        {{DoubleFromBits(0x3c71affc2b91ce27ull), DoubleFromBits(0x0009c49182a3f090ull)}},
        {{DoubleFromBits(0x3c9b6d34589a2ebdull), DoubleFromBits(0x000a0c667b5de564ull)}},
        {{DoubleFromBits(0x3c95277c9ab89880ull), DoubleFromBits(0x000a5503b23e255cull)}},
        {{DoubleFromBits(0x3c8469846e735ab3ull), DoubleFromBits(0x000a9e6b5579fdbfull)}},
        {{DoubleFromBits(0x3c8c1a7792cb3387ull), DoubleFromBits(0x000ae89f995ad3adull)}},
        {{DoubleFromBits(0x3ca22466dc2d1d96ull), DoubleFromBits(0x000b33a2b84f15faull)}},
        {{DoubleFromBits(0x3ca1112eb19505aeull), DoubleFromBits(0x000b7f76f2fb5e46ull)}},
        {{DoubleFromBits(0x3c74ffd70a5fddcdull), DoubleFromBits(0x000bcc1e904bc1d2ull)}},
        {{DoubleFromBits(0x3c736eae30af0cb3ull), DoubleFromBits(0x000c199bdd85529cull)}},
        {{DoubleFromBits(0x3c84e08fd10959acull), DoubleFromBits(0x000c67f12e57d14bull)}},
        {{DoubleFromBits(0x3c676b2c6c921968ull), DoubleFromBits(0x000cb720dcef9069ull)}},
        {{DoubleFromBits(0x3c93700936df99b3ull), DoubleFromBits(0x000d072d4a07897bull)}},
        {{DoubleFromBits(0x3c74a385a63d07a7ull), DoubleFromBits(0x000d5818dcfba487ull)}},
        {{DoubleFromBits(0x3c8e5a50d5c192acull), DoubleFromBits(0x000da9e603db3285ull)}},
        {{DoubleFromBits(0x3c98bb731c4a9792ull), DoubleFromBits(0x000dfc97337b9b5eull)}},
        {{DoubleFromBits(0x3c74b604603a88d3ull), DoubleFromBits(0x000e502ee78b3ff6ull)}},
        {{DoubleFromBits(0x3c916f2792094926ull), DoubleFromBits(0x000ea4afa2a490d9ull)}},
        {{DoubleFromBits(0x3c8ec3bc41aa2008ull), DoubleFromBits(0x000efa1bee615a27ull)}},
        {{DoubleFromBits(0x3c8a64a931d185eeull), DoubleFromBits(0x000f50765b6e4540ull)}},
        {{DoubleFromBits(0x3c77893b4d91cd9dull), DoubleFromBits(0x000fa7c1819e90d8ull)}},
    },
    DoubleFromBits(0x3ff0000000000000ull),
    {0x0010000000000000ull, 0x40862e42fefa39efull, 0x0c086232bdd70000ull},
    DoubleFromBits(0x7ff0000000000000ull),
    DoubleFromBits(0x0000000000000000ull),
    DoubleFromBits(0x7fefffffffffffffull),
    DoubleFromBits(0x0010000000000000ull),
    {0x3c3000003c300000ull, 0x045764ca045764caull},
};

}  // namespace nfs::math::sse2_tables
