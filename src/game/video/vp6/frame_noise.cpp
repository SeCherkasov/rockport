#include "game/video/vp6/frame_noise.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/transcendentals.h"
#include "game/runtime/thread_random.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

namespace nfs::video {
namespace {
template<class Real> auto Round(double value) {
    return math::RoundCalculation<Real>(value);
}

template<class Real> std::array<unsigned char, 256> NoiseLevels(int level) {
    std::array<unsigned char, 256> levels{};
    const double sigma = Round<Real>(Round<Real>((63.0 - level) * 0.012698412698412698) + 1);
    const double variance = Round<Real>(sigma * sigma);
    const double denominator = Round<Real>(variance + variance);
    const double scale = Round<Real>(sigma * Round<Real>(std::sqrt(6.2831853)));
    unsigned filled = 0;
    for (int offset = -32; offset < 32 && filled < levels.size(); ++offset) {
        const double power = -Round<Real>((offset * offset) / denominator);
        const double density = Round<Real>(math::Exponential(power) / scale);
        const double count = Round<Real>(Round<Real>(density * 256) + 0.5);
        if (count >= 1) {
            const unsigned size = static_cast<unsigned>(std::min(count, double(levels.size() - filled)));
            std::fill_n(levels.data() + filled, size, static_cast<unsigned char>(offset));
            filled += size;
        }
    }
    return levels;
}
}

void AddFrameNoise(unsigned char* rows, unsigned width, unsigned height,
                   int pitch, int level, NoiseRoutine routine) {
    const auto levels = math::WithPrecision([&]<class Real>() { return NoiseLevels<Real>(level); });
    unsigned char samples[2048];
    for (auto& value : samples) value = levels[runtime::ThreadRandom::Next() & 255];
    const int low = -std::bit_cast<signed char>(levels[0]);
    const auto group = routine == NoiseRoutine::SixteenPixels ? 16u : 8u;
    const auto count = routine == NoiseRoutine::Scalar ? width
        : std::max(group, (width + group - 1) & ~(group - 1));
    for (unsigned y = 0; y < height; ++y) {
        const auto* noise = samples + (runtime::ThreadRandom::Next() & 255);
        for (unsigned x = 0; x < count; ++x) {
            const int pixel = rows[x];
            const int limited = routine == NoiseRoutine::Scalar
                ? std::clamp(pixel, low, low + 255)
                : std::clamp(pixel, low, 255 - low);
            rows[x] = static_cast<unsigned char>(limited + noise[x]);
        }
        rows += pitch;
    }
}
} // namespace nfs::video
