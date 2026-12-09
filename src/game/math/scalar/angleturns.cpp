#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/math/scalar/turn_units.h"
#include <bit>
#include <cstdint>
namespace nfs::math {

constinit const float fixedPoint16Scale = 65536.0f;
constinit const float piRadians = std::bit_cast<float>(std::uint32_t{0x40490fdb});
constinit const TurnUnits turnUnits = {
    std::bit_cast<float>(std::uint32_t{0x40c90fdb}),
    std::bit_cast<float>(std::uint32_t{0x3e22f983}),
};

namespace {


inline Calculation Wide(float value) { return value; }

// One `fstp DWORD` of the original.
inline float Narrow(Calculation value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The vector part of {x, y, z, w} rescaled to length w: the length is
// sqrt((x*x + y*y) + z*z), w over it is kept wide, and each product is one
// `fstp DWORD`.
template<class Real>
void Rescale_5ce850(const float* value, float* out) {
    const Real length = std::sqrt(
        (Real(value[0]) * value[0] + Real(value[1]) * value[1]) +
        Real(value[2]) * value[2]);
    const Real scale = value[3] / length;
    out[0] = Narrow(scale * value[0]);
    out[1] = Narrow(scale * value[1]);
    out[2] = Narrow(scale * value[2]);
}

}  // namespace

// 0x005CE850, 194 bytes. The angle between the vector parts of two
// {x, y, z, w} records, in turns. Each is rescaled to length w (above);
// the cosine is (z'z + y'y) + x'x of the rescaled parts over
// second.w * first.w, all wide, and its arc cosine through the CRT is
// multiplied by 0x008A2F98 (1 / 2 pi) and left wide in st(0). The two w
// words are only copied and multiplied, never rounded. Nothing in the
// image calls it. cdecl, bare `ret`.
Calculation AngleTurns_5ce850(const float* first, const float* second) {
    return WithPrecision([&]<class Real>() -> Calculation {
        float a[3];
        float b[3];
        Rescale_5ce850<Real>(first, a);
        Rescale_5ce850<Real>(second, b);
        const Real dot =
            (Real(b[2]) * a[2] + Real(b[1]) * a[1]) + Real(b[0]) * a[0];
        const Real cosine = dot / (Real(second[3]) * first[3]);
        return Real(::nfs::math::ArcCosine(cosine) * double(turnUnits.turnsPerRadian));
    });
}

}  // namespace nfs::math


#else
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/math/scalar/turn_units.h"
#include "game/math/original_data/objects.h"

#include <bit>
#include <cstdint>

namespace nfs::math {

constinit const float fixedPoint16Scale = 65536.0f;
constinit const float piRadians = std::bit_cast<float>(std::uint32_t{0x40490fdb});
constinit const TurnUnits turnUnits = {
    std::bit_cast<float>(std::uint32_t{0x40c90fdb}),
    std::bit_cast<float>(std::uint32_t{0x3e22f983}),
};

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// One `fstp DWORD` of the original.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The vector part of {x, y, z, w} rescaled to length w: the length is
// sqrt((x*x + y*y) + z*z), w over it is kept wide, and each product is one
// `fstp DWORD`.
void Rescale_5ce850(const float* value, float* out) {
    const long double length = ::nfs::SquareRoot(
        (Wide(value[0]) * value[0] + Wide(value[1]) * value[1]) +
        Wide(value[2]) * value[2]);
    const long double scale = value[3] / length;
    out[0] = Narrow(scale * value[0]);
    out[1] = Narrow(scale * value[1]);
    out[2] = Narrow(scale * value[2]);
}

}  // namespace

// 0x005CE850, 194 bytes. The angle between the vector parts of two
// {x, y, z, w} records, in turns. Each is rescaled to length w (above);
// the cosine is (z'z + y'y) + x'x of the rescaled parts over
// second.w * first.w, all wide, and its arc cosine through the CRT is
// multiplied by 0x008A2F98 (1 / 2 pi) and left wide in st(0). The two w
// words are only copied and multiplied, never rounded. Nothing in the
// image calls it. cdecl, bare `ret`.
long double AngleTurns_5ce850(const float* first, const float* second) {
    float a[3];
    float b[3];
    Rescale_5ce850(first, a);
    Rescale_5ce850(second, b);
    const long double dot =
        (Wide(b[2]) * a[2] + Wide(b[1]) * a[1]) + Wide(b[0]) * a[0];
    const long double cosine = dot / (Wide(second[3]) * first[3]);
    return ::nfs::math::ArcCosine(cosine) * Global<const float>(NFS_AT(rdata_008A2F98));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005ce850, nfs::math::AngleTurns_5ce850);
NFS_DIAGNOSTIC_CODE(0x005ce850, nfs::math::AngleTurns_5ce850);

#endif
