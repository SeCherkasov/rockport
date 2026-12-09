#include <bit>
#include <cstring>

#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/vectors/vector_transform.h"
#include "game/nis/activity_location.h"
#include "game/world/render/matrix_multiply.h"

namespace nfs::nis {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
float Quiet(float value) {
    volatile math::Calculation wide = value;
    return static_cast<float>(wide);
}
void StoreFloat(volatile unsigned* out, float value) {
    *out = std::bit_cast<unsigned>(value);
}
}  // namespace
// 6EA330: copy source words before converting render coordinates and heading.
void SetActivityStartLocation(ActivityLocation& location, const float* position,
                              const volatile unsigned& angle) {
    const auto* words = reinterpret_cast<const volatile AliasWord*>(position);
    location.startPosition[0] = words[0];
    location.startPosition[1] = words[1];
    location.startPosition[2] = words[2];
    const float x = -Quiet(*static_cast<const volatile float*>(position));
    const unsigned capturedAngle = angle;
    const float y = Quiet(*static_cast<const volatile float*>(position + 1));
    const unsigned z = words[2];
    StoreFloat(location.renderPosition + 1, x);
    location.renderPosition[0] = z;
    StoreFloat(location.renderPosition + 2, y);
    location.renderPosition[4] = capturedAngle;
    const unsigned reloadedAngle = angle;
    int tag;
    math::WithPrecision([&]<class Real> {
        const auto scaled = math::RoundCalculation<Real>(
            math::Calculation(std::bit_cast<float>(reloadedAngle)) *
            math::FixedPoint16Scale());
        tag = math::IntegerConversion::ToInt32(scaled);
    });
    const unsigned short heading = static_cast<unsigned short>(tag);
    anim::SetPlaybackOrigin(location.origin, location.renderPosition, heading);
}
// 6EA390. Input aliases are reloaded after renderPosition has been published.
void SetActivityRenderStartLocation(ActivityLocation& location, const float* position,
                                    const volatile unsigned& angle) {
    const volatile math::Calculation y =
        *static_cast<const volatile float*>(position + 1);
    const auto* words = reinterpret_cast<const volatile AliasWord*>(position);
    const unsigned x = words[0];
    const volatile math::Calculation z =
        *static_cast<const volatile float*>(position + 2);
    location.renderPosition[0] = x;
    const unsigned capturedAngle = angle;
    StoreFloat(location.renderPosition + 1, static_cast<float>(y));
    StoreFloat(location.renderPosition + 2, static_cast<float>(z));
    const volatile math::Calculation newZ =
        *static_cast<const volatile float*>(position + 2);
    const volatile math::Calculation newX = *static_cast<const volatile float*>(position);
    const volatile math::Calculation newY =
        *static_cast<const volatile float*>(position + 1);
    StoreFloat(location.startPosition, static_cast<float>(-newY));
    StoreFloat(location.startPosition + 1, static_cast<float>(newZ));
    StoreFloat(location.startPosition + 2, static_cast<float>(newX));
    math::WithPrecision([&]<class Real> {
        StoreFloat(location.renderPosition + 4,
                   math::StoreCalculation32(math::IntegerFloatProduct<Real>(
                       int(capturedAngle & 0xffffu), 0x1p-16f)));
    });
    const unsigned short heading = static_cast<unsigned short>(capturedAngle);
    anim::SetPlaybackOrigin(location.origin, words, heading);
}
// 6EA490: camera-space points travel through the same origin matrices as actors.
bool GetActivityNisStartLocation(ActivityLocation& location,
                                 float* const volatile& output) {
    const unsigned loaded = location.loadedScene;
    if (!loaded) return false;
    void* const data = location.camera(location.owner, loaded, location.cameraTrack);
    if (!data) return false;
    const unsigned char kind = location.cameraKind(data);
    alignas(16) float eye[4]{};
    if (kind == 1)
        location.eye(data, 0, eye);
    else if (kind == 3) {
        alignas(16) float local[4]{};
        alignas(16) float spin[16], shift[16], product[16];
        location.eye(data, 0, local);
        const unsigned active = 1;
        anim::BuildPlaybackOriginMatrices(location.origin, location.world, spin, shift,
                                          active);
        world::eMulMatrix(product, spin, shift);
        math::eMulVector3(eye, product, local);
    } else
        return false;
    float* const result = output;
    const float negativeY = -Quiet(eye[1]);
    const unsigned z = std::bit_cast<unsigned>(eye[2]);
    const unsigned x = std::bit_cast<unsigned>(eye[0]);
    result[0] = negativeY;
    std::memcpy(result + 1, &z, sizeof z);
    std::memcpy(result + 2, &x, sizeof x);
    return true;
}
// 6EF420: cached outputs retain raw X/Y/Z word publication order.
float* GetActivityRaceStartLocation(ActivityLocation& location) {
    if (location.useCached)
        return reinterpret_cast<float*>(const_cast<unsigned*>(location.cachedPosition));
    float position[3];
    float* output = position;
    if (GetActivityNisStartLocation(location, output)) {
        const unsigned x = std::bit_cast<unsigned>(position[0]);
        const unsigned y = std::bit_cast<unsigned>(position[1]);
        location.cachedPosition[0] = x;
        const unsigned z = std::bit_cast<unsigned>(position[2]);
        location.cachedPosition[1] = y;
        location.cachedPosition[2] = z;
    } else {
        const unsigned x = location.startPosition[0];
        location.cachedPosition[0] = x;
        const unsigned y = location.startPosition[1], z = location.startPosition[2];
        location.cachedPosition[1] = y;
        location.cachedPosition[2] = z;
    }
    return reinterpret_cast<float*>(const_cast<unsigned*>(location.cachedPosition));
}
}  // namespace nfs::nis
