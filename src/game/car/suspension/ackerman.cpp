#include "game/car/suspension/ackerman.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/transforms/transform.h"
#include <bit>
#include <cstddef>
namespace nfs::car {
static_assert(offsetof(AckermanAxle, spread) == 0x20);
static_assert(offsetof(AckermanAxle, base) == 0x54);
void ComputeAckerman(const AckermanAxle& axle, float turns, const void* basis, float* first, float* second) {
    math::WithPrecision([&]<class Real>() {
        const float spread = axle.spread, base = axle.base;
        const float turn = std::bit_cast<float>(0x40c90fdbu), half = std::bit_cast<float>(0x40490fdbu);
        const auto Narrow = [](math::Calculation value) {
            volatile float result = value;
            return result;
        };
        Real angle = Real(turns) * turn;
        if (angle > half)
            angle = angle - turn;
        bool rightward = true;
        if (angle < 0) {
            rightward = false;
            angle = -angle;
        }
        const float split = Narrow((Real(base) * angle) / (angle * spread + base));
        const float outer = rightward ? split : Narrow(-angle);
        const float inner = rightward ? Narrow(angle) : -split;
        float ray[3]{};
        ray[1] = 0;
        ray[2] = Narrow(::nfs::Cosine(math::Calculation(inner)));
        ray[0] = Narrow(::nfs::Sine(math::Calculation(inner)));
        math::TransformVector_401670(ray, basis, ray);
        second[0] = ray[0];
        second[1] = ray[1];
        second[2] = ray[2];
        second[3] = inner;
        ray[1] = 0;
        ray[2] = Narrow(::nfs::Cosine(math::Calculation(outer)));
        ray[0] = Narrow(::nfs::Sine(math::Calculation(outer)));
        math::TransformVector_401670(ray, basis, ray);
        first[0] = ray[0];
        first[1] = ray[1];
        first[2] = ray[2];
        first[3] = outer;
    });
}
} // namespace nfs::car
