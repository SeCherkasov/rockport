#include "game/world/collision/collision_computations.h"
#include "game/math/native_transcendentals.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace nfs::math {
void CrossProduct_444dc0(const float*, const float*, float*);
}

namespace nfs::world {
namespace {
template <class T> T Read(const void* p, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset, sizeof value);
    return value;
}
template <class T> void Write(void* p, unsigned offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof value);
}
template <class Real> float Narrow(Real value) {
    volatile float stored = value;
    return stored;
}
template <class Real> Real Root(Real value) { return static_cast<Real>(::nfs::SquareRoot(value)); }
template <class Real> Real F(const void* p, unsigned offset) { return Read<float>(p, offset); }

template <class Real>
void Sweep(const float* position, float* probe, const float* last, const float* previous, bool moving,
           float radius, float* out) {
    float step = radius;
    if (moving) {
        const Real x = Real(position[0]) - last[0], y = Real(position[1]) - last[1],
                   z = Real(position[2]) - last[2];
        const float squared = Narrow((x * x + z * z) + y * y);
        const Real length = Root<Real>(squared);
        step = Narrow(length);
        if (!(length > 5.0f)) {
            float direction[3] = {Narrow(Real(position[0]) - previous[0]),
                                  Narrow(Real(position[1]) - previous[1]),
                                  Narrow(Real(position[2]) - previous[2])};
            math::VectorNormalization::IntoGated(direction, direction);
            const Real scale = Real(step) * 2.5f;
            const Real x = Real(direction[0]) * scale, y = Real(direction[1]) * scale,
                       z = Real(direction[2]) * scale;
            probe[0] = Narrow(x + position[0]);
            probe[1] = Narrow(y + position[1]);
            probe[2] = Narrow(z + position[2]);
            const float squared = Narrow((z * z + y * y) + x * x);
            const Real reach = (Root<Real>(squared) + radius) + Real(0x1.99999ap-4f);
            *out = Narrow(reach);
            *out = Narrow(reach > 25.0f ? Real(25.0f) : reach);
            return;
        }
    }
    const Real expanded = Real(radius) * 0x1.19999ap0f;
    for (unsigned i = 0; i < 3; ++i)
        Write(probe, i * 4, Read<std::uint32_t>(position, i * 4));
    *out = Narrow(expanded);
}

template <class Real> void Position(const void* instance, float* output) {
    output[0] = Narrow(
        (-F<Real>(instance, 0) * F<Real>(instance, 48) - F<Real>(instance, 4) * F<Real>(instance, 52)) -
        F<Real>(instance, 8) * F<Real>(instance, 56));
    output[2] = Narrow(
        (-F<Real>(instance, 48) * F<Real>(instance, 32) - F<Real>(instance, 36) * F<Real>(instance, 52)) -
        F<Real>(instance, 40) * F<Real>(instance, 56));
    if ((Read<unsigned char>(instance, 0x12) & 3u) != 0) {
        float cross[4];
        math::CrossProduct_444dc0(static_cast<const float*>(instance) + 8,
                                  static_cast<const float*>(instance), cross);
        output[1] =
            Narrow((-Real(cross[0]) * F<Real>(instance, 48) - Real(cross[1]) * F<Real>(instance, 52)) -
                   Real(cross[2]) * F<Real>(instance, 56));
    } else
        output[1] = Narrow(-F<Real>(instance, 52));
}

template <class Real> void Upright(const void* triangle, float* result) {
    const Real ax = F<Real>(triangle, 16) - F<Real>(triangle, 0),
               ay = F<Real>(triangle, 20) - F<Real>(triangle, 4),
               az = F<Real>(triangle, 24) - F<Real>(triangle, 8);
    const float bx = Narrow(F<Real>(triangle, 0) - F<Real>(triangle, 32)),
                by = Narrow(F<Real>(triangle, 4) - F<Real>(triangle, 36));
    const Real bz = F<Real>(triangle, 8) - F<Real>(triangle, 40);
    float cross[3] = {Narrow(ay * bz - Real(by) * az), Narrow(Real(bx) * az - bz * ax),
                      Narrow(Real(by) * ax - Real(bx) * ay)};
    if (cross[0] == 0 && cross[1] == 0 && cross[2] == 0) {
        result[0] = 0;
        result[1] = 1;
        result[2] = 0;
    } else
        math::NormaliseThreeOrCopyBody(cross, result);
    if (result[1] < 0) {
        result[0] = Narrow(-Real(result[0]));
        result[1] = Narrow(-Real(result[1]));
        result[2] = Narrow(-Real(result[2]));
    }
    if (result[1] >= std::bit_cast<float>(0x3f7ff972u))
        Write(result, 4, 0x3f7ff972u);
}

template <class Real> unsigned char SegmentSpace(const void* at, const void* from, void* result) {
    const Real dx = F<Real>(at, 0) - F<Real>(from, 0);
    if (std::abs(dx) < 0x1.a36e2ep-14f && std::abs(F<Real>(at, 4) - F<Real>(from, 4)) < 0x1.a36e2ep-14f &&
        std::abs(F<Real>(at, 8) - F<Real>(from, 8)) < 0x1.a36e2ep-14f)
        return 0;
    auto* matrix = static_cast<float*>(result);
    matrix[4] = Narrow(dx);
    matrix[5] = Narrow(F<Real>(at, 4) - F<Real>(from, 4));
    matrix[7] = 0;
    matrix[6] = Narrow(F<Real>(at, 8) - F<Real>(from, 8));
    const Real x = matrix[4], y = matrix[5], z = matrix[6];
    const float squared = Narrow((x * x + y * y) + z * z);
    const Real length = Root<Real>(squared);
    const Real scale = length != 0 ? Real(1) / length : Real(0);
    matrix[4] = Narrow(scale * matrix[4]);
    const Real upright = scale * matrix[5];
    matrix[5] = Narrow(upright);
    matrix[6] = Narrow(scale * matrix[6]);
    if (std::abs(upright) > 0x1.69fbe8p-1f) {
        matrix[0] = 1;
        matrix[1] = 0;
    } else {
        matrix[0] = 0;
        matrix[1] = 1;
    }
    matrix[2] = 0;
    matrix[3] = 0;
    math::CrossProduct_444dc0(matrix, matrix + 4, matrix + 8);
    matrix[11] = 0;
    const Real cx = matrix[8], cy = matrix[9], cz = matrix[10];
    const float crossSquared = Narrow((cx * cx + cy * cy) + cz * cz);
    Real crossScale = 0;
    if (crossSquared != 0) {
        const Real crossLength = Root<Real>(crossSquared);
        if (crossLength != 0)
            crossScale = Real(1) / crossLength;
    }
    matrix[8] = Narrow(crossScale * matrix[8]);
    matrix[9] = Narrow(crossScale * matrix[9]);
    matrix[10] = Narrow(crossScale * matrix[10]);
    math::CrossProduct_444dc0(matrix + 4, matrix + 8, matrix);
    const auto ax = Read<std::uint32_t>(at, 0), ay = Read<std::uint32_t>(at, 4),
               az = Read<std::uint32_t>(at, 8);
    Write(result, 48, ax);
    Write(result, 52, ay);
    Write(result, 56, az);
    matrix[15] = 1;
    return 1;
}

} // namespace

void SweepColliderBounds(const float* p, float* probe, const float* last, const float* previous, bool moving,
                         float radius, float* out) {
    math::WithPrecision([&]<class Real>() { Sweep<Real>(p, probe, last, previous, moving, radius, out); });
}
void CalculateCollisionInstancePosition(const void* p, float* output) {
    math::WithPrecision([&]<class Real>() { Position<Real>(p, output); });
}
void PublishUprightNormal(const void* triangle, float* result) {
    math::WithPrecision([&]<class Real>() { Upright<Real>(triangle, result); });
}
math::Calculation PlaneHeight(const float* normal, const float* point, const float* query) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        if (normal[1] == 0)
            return point[1];
        const Real along = (Real(query[2]) - point[2]) * normal[2] + (Real(query[0]) - point[0]) * normal[0];
        return Real(point[1]) - along / normal[1];
    });
}
unsigned char MakeSegmentSpace(const void* at, const void* from, void* matrix) {
    return math::WithPrecision([&]<class Real>() { return SegmentSpace<Real>(at, from, matrix); });
}

} // namespace nfs::world
