#if defined(__x86_64__)
#include "game/camera/motion/camera_shake_noise.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include <bit>
namespace nfs::camera {
namespace {
template <class Real> math::Calculation R(math::Calculation value) {
    return math::RoundCalculation<Real>(value);
}
unsigned Hash(unsigned seed) {
    const unsigned mixed = seed ^ (seed << 13);
    return ((mixed * mixed * 0x3d73u + 0xc0ae5u) * mixed - 0x2df722f3u) & 0x7fffffffu;
}
template <class Real> math::Calculation Decode(unsigned hash) {
    return R<Real>(1.0 - math::IntegerFloatProduct<Real>(static_cast<int>(hash), 0x1p-30f));
}
template <class Real> math::Calculation Interpolate(float position) {
    const int truncated =
        std::bit_cast<int>(static_cast<unsigned>(math::IntegerConversion::ToInt64(position)));
    auto floor = math::Calculation(truncated);
    if (floor > position)
        floor = R<Real>(floor - 1);
    const int lattice = std::bit_cast<int>(static_cast<unsigned>(math::IntegerConversion::ToInt64(floor)));
    const auto fraction = R<Real>(math::Calculation(position) - lattice);
    const auto left = Decode<Real>(Hash(std::bit_cast<unsigned>(lattice)));
    const auto right = Decode<Real>(Hash(std::bit_cast<unsigned>(lattice) + 1));
    return R<Real>(R<Real>(R<Real>(1 - fraction) * left) + R<Real>(fraction * right));
}
} // namespace
math::Calculation CameraShakeNoise::Lattice(int seed) {
    return math::WithPrecision(
        [&]<class Real>() { return Decode<Real>(Hash(std::bit_cast<unsigned>(seed))); });
}
math::Calculation CameraShakeNoise::Interpolated(float position) {
    return math::WithPrecision([&]<class Real>() { return Interpolate<Real>(position); });
}
float CameraShakeNoise::Fractal(float position) {
    return math::WithPrecision([&]<class Real>() {
        float frequency = 1, amplitude = 1, sum = 0;
        for (unsigned octave = 0; octave != 6; ++octave) {
            const float sample = math::StoreCalculation32(R<Real>(math::Calculation(frequency) * position));
            const auto noise = Interpolate<Real>(sample);
            sum = math::StoreCalculation32(R<Real>(R<Real>(noise * amplitude) + sum));
            frequency = math::StoreCalculation32(R<Real>(math::Calculation(frequency) + frequency));
            amplitude = math::StoreCalculation32(R<Real>(math::Calculation(amplitude) * .5f));
        }
        return sum;
    });
}
} // namespace nfs::camera
NFS_BIND_CODE(0x00467250, nfs::camera::CameraShakeNoise::Lattice);
NFS_DIAGNOSTIC_CODE(0x00467250, nfs::camera::CameraShakeNoise::Lattice);
NFS_BIND_CODE(0x00467290, nfs::camera::CameraShakeNoise::Interpolated);
NFS_DIAGNOSTIC_CODE(0x00467290, nfs::camera::CameraShakeNoise::Interpolated);
NFS_BIND_CODE(0x00467350, nfs::camera::CameraShakeNoise::Fractal);
NFS_DIAGNOSTIC_CODE(0x00467350, nfs::camera::CameraShakeNoise::Fractal);
#endif
