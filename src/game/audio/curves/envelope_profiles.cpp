#include "game/audio/curves/envelope_profiles.h"

#include <bit>

namespace nfs::audio {
namespace {

constinit RangeCurve redlineCurve{1.0f, 5.0f, 1.0f, 5.0f, 0.0f, 1.0f, 0, {}};

constexpr EnvelopePoint Point(std::uint32_t timeBits, std::int32_t first, std::int32_t second) {
    return {std::bit_cast<float>(timeBits), first, second};
}

// Stock 0x008eeb40.
constexpr EnvelopePoint kDefaultProfile[] = {
    Point(0x00000000u, 1000, 0), Point(0x3e99999au, 1631, 83),
    Point(0x3f19999au, 2833, 100), Point(0x3f666667u, 4250, 100),
    Point(0x3f99999au, 5856, 100), Point(0x3fc00000u, 6746, 70),
    Point(0x3fe66667u, 6098, 0), Point(0x40066666u, 5970, 30),
    Point(0x4019999au, 7556, 100), Point(0x402cccccu, 9337, 100),
    Point(0x40400000u, 9939, 100), Point(0x40533334u, 9946, 100),
    Point(0x40666667u, 9964, 100), Point(0x40799999u, 9906, 100),
    Point(0x40866666u, 9348, 16), Point(0x40900000u, 8678, 0),
    Point(0x4099999au, 7979, 0), Point(0x40a33334u, 7267, 0),
    Point(0x40acccccu, 6551, 0), Point(0x40b66666u, 5830, 0),
    Point(0x40c00000u, 5111, 0), Point(0x40c99999u, 4395, 0),
    Point(0x40d33334u, 3676, 0), Point(0x40dcccccu, 2959, 0),
    Point(0x40e66667u, 2377, 0), Point(0x40f00000u, 2137, 0),
    Point(0x40f99999u, 1897, 0), Point(0x4101999au, 1657, 0),
};

// Stock 0x008eec90.
constexpr EnvelopePoint kProfile6[] = {
    Point(0x00000000u, 1000, 0), Point(0x3e99999au, 1052, 10),
    Point(0x3f19999au, 2010, 96), Point(0x3f666667u, 3285, 100),
    Point(0x3f99999au, 4770, 100), Point(0x3fc00000u, 6427, 100),
    Point(0x3fe66667u, 7965, 90), Point(0x40066666u, 7571, 3),
    Point(0x4019999au, 6864, 0), Point(0x402cccccu, 6219, 10),
    Point(0x40400000u, 7544, 96), Point(0x40533334u, 9154, 90),
    Point(0x40666667u, 8831, 3), Point(0x40799999u, 8154, 0),
    Point(0x40866666u, 7443, 0), Point(0x40900000u, 6727, 0),
    Point(0x4099999au, 6008, 0), Point(0x40a33334u, 5291, 0),
    Point(0x40acccccu, 4572, 0), Point(0x40b66666u, 3853, 0),
    Point(0x40c00000u, 3137, 0), Point(0x40c99999u, 2433, 0),
    Point(0x40d33334u, 2193, 0),
};

// Stock 0x008eeda8.
constexpr EnvelopePoint kProfile7[] = {
    Point(0x00000000u, 1037, 47), Point(0x3e99999au, 1192, 54),
    Point(0x3f19999au, 1674, 72), Point(0x3f666667u, 2496, 85),
    Point(0x3f99999au, 3506, 87), Point(0x3fc00000u, 4960, 100),
    Point(0x3fe66667u, 6634, 100), Point(0x40066666u, 8375, 97),
    Point(0x4019999au, 8146, 12), Point(0x402cccccu, 7455, 0),
    Point(0x40400000u, 6741, 0), Point(0x40533334u, 6022, 0),
    Point(0x40666667u, 5304, 0), Point(0x40799999u, 4591, 0),
    Point(0x40866666u, 3872, 0), Point(0x40900000u, 3272, 20),
    Point(0x4099999au, 2823, 6), Point(0x40a33334u, 2302, 0),
    Point(0x40acccccu, 2062, 0), Point(0x40b66666u, 1822, 0),
};

// Stock 0x008eee98.
constexpr EnvelopePoint kProfile8[] = {
    Point(0x00000000u, 2476, 100), Point(0x3e99999au, 2714, 100),
    Point(0x3f19999au, 2763, 100), Point(0x3f666667u, 2747, 100),
    Point(0x3f99999au, 2944, 100), Point(0x3fc00000u, 3093, 100),
    Point(0x3fe66667u, 3240, 100), Point(0x40066666u, 3393, 100),
    Point(0x4019999au, 3550, 100), Point(0x402cccccu, 3707, 100),
    Point(0x40400000u, 3868, 100), Point(0x40533334u, 4031, 100),
    Point(0x40666667u, 4197, 100), Point(0x40799999u, 4365, 100),
    Point(0x40866666u, 4535, 100), Point(0x40900000u, 4707, 100),
    Point(0x4099999au, 4882, 100), Point(0x40a33334u, 5058, 100),
    Point(0x40acccccu, 5230, 100), Point(0x40b66666u, 5409, 100),
    Point(0x40c00000u, 5591, 100), Point(0x40c99999u, 5773, 100),
    Point(0x40d33334u, 5958, 100), Point(0x40dcccccu, 6144, 100),
    Point(0x40e66667u, 6330, 100), Point(0x40f00000u, 6518, 100),
    Point(0x40f99999u, 6542, 16), Point(0x4101999au, 6430, 0),
    Point(0x41066666u, 6328, 14), Point(0x410b3334u, 6359, 76),
    Point(0x41100000u, 6538, 100), Point(0x4114ccccu, 6727, 100),
    Point(0x4119999au, 6916, 100), Point(0x411e6666u, 7105, 100),
    Point(0x41233334u, 7295, 100), Point(0x41280000u, 7485, 100),
    Point(0x412cccccu, 7675, 100), Point(0x4131999au, 7866, 100),
    Point(0x41366666u, 8058, 100), Point(0x413b3334u, 8234, 90),
    Point(0x41400000u, 8048, 3), Point(0x4144ccccu, 7614, 0),
    Point(0x41499999u, 7136, 0), Point(0x414e6667u, 6689, 0),
    Point(0x41533334u, 6246, 0), Point(0x41580000u, 5909, 0),
    Point(0x415cccccu, 5722, 0), Point(0x41619999u, 5582, 0),
    Point(0x41666667u, 8915, 62), Point(0x416b3334u, 9083, 68),
    Point(0x41700000u, 8884, 6), Point(0x4174ccccu, 8618, 0),
    Point(0x41799999u, 8182, 0), Point(0x417e6667u, 7646, 0),
    Point(0x4181999au, 7014, 0), Point(0x41840000u, 6275, 0),
    Point(0x41866666u, 5443, 0), Point(0x4188ccccu, 4696, 0),
    Point(0x418b3334u, 4412, 0), Point(0x418d999au, 4134, 0),
    Point(0x41900000u, 3862, 0), Point(0x41926666u, 3595, 0),
    Point(0x4194ccccu, 3335, 0), Point(0x41973334u, 3079, 0),
    Point(0x4199999au, 2829, 0), Point(0x419c0000u, 2582, 0),
    Point(0x419e6666u, 2342, 0), Point(0x41a0ccccu, 2106, 0),
};

// Stock 0x008ef1c8.
constexpr EnvelopePoint kProfile9[] = {
    Point(0x00000000u, 1588, 0), Point(0x3e99999au, 1546, 49),
    Point(0x3f19999au, 1580, 50), Point(0x3f666667u, 1701, 76),
    Point(0x3f99999au, 1983, 94), Point(0x3fc00000u, 2410, 100),
    Point(0x3fe66667u, 2856, 100), Point(0x40066666u, 3318, 100),
    Point(0x4019999au, 3785, 100), Point(0x402cccccu, 4266, 100),
    Point(0x40400000u, 4759, 100), Point(0x40533334u, 5266, 100),
    Point(0x40666667u, 5597, 70), Point(0x40799999u, 5379, 0),
    Point(0x40866666u, 5193, 28), Point(0x40900000u, 5612, 100),
    Point(0x4099999au, 6160, 100), Point(0x40a33334u, 6729, 100),
    Point(0x40acccccu, 7335, 100), Point(0x40b66666u, 7977, 94),
    Point(0x40c00000u, 7922, 7), Point(0x40c99999u, 7648, 0),
    Point(0x40d33334u, 7363, 0), Point(0x40dcccccu, 7294, 30),
    Point(0x40e66667u, 7890, 100), Point(0x40f00000u, 8600, 100),
    Point(0x40f99999u, 9347, 100), Point(0x4101999au, 9884, 90),
    Point(0x41066666u, 9648, 3), Point(0x410b3334u, 9380, 0),
    Point(0x41100000u, 8849, 0), Point(0x4114ccccu, 8384, 0),
    Point(0x4119999au, 7958, 0), Point(0x411e6666u, 7550, 0),
    Point(0x41233334u, 7170, 0), Point(0x41280000u, 6808, 0),
    Point(0x412cccccu, 6460, 0), Point(0x4131999au, 6132, 0),
    Point(0x41366666u, 5827, 0), Point(0x413b3334u, 5105, 0),
    Point(0x41400000u, 4390, 0), Point(0x4144ccccu, 3671, 0),
    Point(0x41499999u, 3038, 0), Point(0x414e6667u, 3339, 0),
    Point(0x41533334u, 3644, 0), Point(0x41580000u, 3558, 0),
    Point(0x415cccccu, 3305, 0), Point(0x41619999u, 3049, 0),
    Point(0x41666667u, 2799, 0), Point(0x416b3334u, 2553, 0),
    Point(0x41700000u, 2313, 0), Point(0x4174ccccu, 2077, 0),
    Point(0x41799999u, 1847, 0), Point(0x417e6667u, 1612, 0),
    Point(0x4181999au, 1372, 0), Point(0x41840000u, 1132, 0),
    Point(0x41866666u, 1004, 0),
};

// Stock 0x008ef478.
constexpr EnvelopePoint kProfile10[] = {
    Point(0x00000000u, 1864, 96), Point(0x3e99999au, 3111, 100),
    Point(0x3f19999au, 4570, 100), Point(0x3f666667u, 6211, 100),
    Point(0x3f99999au, 7707, 81), Point(0x3fc00000u, 8127, 47),
    Point(0x3fe66667u, 8455, 49), Point(0x40066666u, 8571, 38),
    Point(0x4019999au, 8611, 38), Point(0x402cccccu, 8650, 38),
    Point(0x40400000u, 8689, 38), Point(0x40533334u, 8731, 38),
    Point(0x40666667u, 8629, 24), Point(0x40799999u, 8023, 0),
    Point(0x40866666u, 7315, 0), Point(0x40900000u, 6590, 0),
    Point(0x4099999au, 5879, 0), Point(0x40a33334u, 5290, 21),
    Point(0x40acccccu, 6618, 100), Point(0x40b66666u, 6547, 16),
    Point(0x40c00000u, 5839, 0), Point(0x40c99999u, 7064, 83),
    Point(0x40d33334u, 7489, 37), Point(0x40dcccccu, 6814, 0),
    Point(0x40e66667u, 6098, 0), Point(0x40f00000u, 5376, 0),
    Point(0x40f99999u, 4663, 0), Point(0x4101999au, 3947, 0),
    Point(0x41066666u, 3227, 0), Point(0x410b3334u, 2525, 0),
    Point(0x41100000u, 2187, 0), Point(0x4114ccccu, 1947, 0),
    Point(0x4119999au, 1707, 0), Point(0x411e6666u, 1467, 0),
    Point(0x41233334u, 1227, 0),
};

// Stock 0x008ef620.
constexpr EnvelopePoint kProfile11[] = {
    Point(0x00000000u, 1148, 30), Point(0x3e99999au, 2207, 100),
    Point(0x3f19999au, 3517, 100), Point(0x3f666667u, 5035, 100),
    Point(0x3f99999au, 6716, 100), Point(0x3fc00000u, 8489, 100),
    Point(0x3fe66667u, 9788, 100), Point(0x40066666u, 9508, 16),
    Point(0x4019999au, 8852, 0), Point(0x402cccccu, 8161, 0),
    Point(0x40400000u, 7450, 0), Point(0x40533334u, 6733, 0),
    Point(0x40666667u, 6013, 0), Point(0x40799999u, 6603, 60),
    Point(0x40866666u, 8317, 100), Point(0x40900000u, 8107, 16),
    Point(0x4099999au, 7414, 0), Point(0x40a33334u, 7371, 30),
    Point(0x40acccccu, 9029, 100), Point(0x40b66666u, 9892, 100),
    Point(0x40c00000u, 9783, 70), Point(0x40c99999u, 9170, 0),
    Point(0x40d33334u, 8492, 0), Point(0x40dcccccu, 7793, 0),
    Point(0x40e66667u, 7077, 0), Point(0x40f00000u, 6360, 0),
    Point(0x40f99999u, 5646, 0), Point(0x4101999au, 4927, 0),
    Point(0x41066666u, 4209, 0), Point(0x410b3334u, 3496, 0),
    Point(0x41100000u, 2776, 0),
};

// Stock 0x008ef798.
constexpr EnvelopePoint kProfile12[] = {
    Point(0x00000000u, 1220, 30), Point(0x3e99999au, 2300, 100),
    Point(0x3f19999au, 3634, 100), Point(0x3f666667u, 5163, 100),
    Point(0x3f99999au, 6849, 100), Point(0x3fc00000u, 7537, 42),
    Point(0x3fe66667u, 7288, 21), Point(0x40066666u, 6711, 0),
    Point(0x4019999au, 5991, 0), Point(0x402cccccu, 6775, 83),
    Point(0x40400000u, 8390, 90), Point(0x40533334u, 8085, 3),
    Point(0x40666667u, 8402, 60), Point(0x40799999u, 9433, 70),
    Point(0x40866666u, 9375, 30), Point(0x40900000u, 9824, 70),
    Point(0x4099999au, 9844, 30), Point(0x40a33334u, 9837, 70),
    Point(0x40acccccu, 9919, 70), Point(0x40b66666u, 9644, 40),
    Point(0x40c00000u, 9840, 60), Point(0x40c99999u, 9784, 70),
    Point(0x40d33334u, 9172, 0), Point(0x40dcccccu, 8492, 0),
    Point(0x40e66667u, 7795, 0), Point(0x40f00000u, 7079, 0),
    Point(0x40f99999u, 6360, 0), Point(0x4101999au, 5649, 0),
    Point(0x41066666u, 4927, 0), Point(0x410b3334u, 4210, 0),
};

template <std::size_t Count>
constexpr EnvelopeProfile Profile(const EnvelopePoint (&points)[Count]) {
    static_assert(Count >= 2);
    return {points, static_cast<int>(Count - 1)};
}

}  // namespace

EnvelopeProfile SelectEnvelopeProfile(unsigned selector) {
    switch (selector) {
    case 0: return Profile(kProfile6);
    case 1: return Profile(kProfile7);
    case 2: return Profile(kProfile8);
    case 3: return Profile(kProfile9);
    case 4: return Profile(kProfile10);
    case 5: return Profile(kProfile11);
    case 6: return Profile(kProfile12);
    default: return Profile(kDefaultProfile);
    }
}

RangeCurve& EngineRedlineCurve() {
    return redlineCurve;
}

}  // namespace nfs::audio
