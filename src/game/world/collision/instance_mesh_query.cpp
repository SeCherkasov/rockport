#include "game/world/collision/instance_query.h"
#include "game/world/collision/collision_computations.h"
#include "game/math/calculation.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/legacy/geometry_extra.h"
#include "game/math/transforms/transform.h"
#include "game/math/vectors/cross.h"
#include <bit>
#include <cstdint>
#include <cstring>

namespace nfs::math {
void CrossProduct_444dc0(const float*, const float*, float*);
#if !defined(__x86_64__)
void InvertRigidTransformInPlace(void*);
#endif
} // namespace nfs::math
namespace nfs::world {
namespace {
template <class T> T Read(const void* data, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const std::byte*>(data) + offset, sizeof value);
    return value;
}
template <class Real> float Narrow(Real value) {
    volatile float result = static_cast<float>(value);
    return result;
}
float MinimumY(const float* face) {
    float value = face[1] < face[5] ? face[1] : face[5];
    return value < face[9] ? value : face[9];
}
unsigned FaceFlags(const void* face) { return Read<unsigned char>(face, 0x2d); }
// 0x762640: retain transformed preceding vertices and unpack only the new one.
void ShiftTriangle(const std::byte* record, unsigned index, const float* base, float* face) {
    for (unsigned axis = 0; axis < 3; ++axis)
        std::memcpy(face + axis, face + 4 + axis, 4);
    for (unsigned axis = 0; axis < 3; ++axis)
        std::memcpy(face + 4 + axis, face + 8 + axis, 4);
    math::WithPrecision([&]<class Real>() {
        for (unsigned axis = 0; axis < 3; ++axis)
            face[8 + axis] =
                Narrow(Real(Read<std::int16_t>(record, (index + 2) * 8 + axis * 2)) * Real(1.0f / 128) +
                       Real(base[axis]));
    });
    std::memcpy(reinterpret_cast<std::byte*>(face) + 0x2c, record + (index + 2) * 8 + 6, 2);
}
// 0x763D40 narrows all six differences before its cross call.
void FaceNormal(const float* face, float* result) {
    float first[3], second[3], cross[3];
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 3; ++i)
            first[i] = Narrow(Real(face[4 + i]) - Real(face[i]));
        for (unsigned i = 0; i < 3; ++i)
            second[i] = Narrow(Real(face[i]) - Real(face[8 + i]));
    });
    math::CrossIntoLast(first, second, cross);
    if (cross[0] == 0 && cross[1] == 0 && cross[2] == 0) {
        result[0] = 0;
        result[1] = 1;
        result[2] = 0;
    } else
        math::NormaliseThreeOrCopyBody(cross, result);
    if (result[1] < 0)
        for (unsigned i = 0; i < 3; ++i)
            result[i] = -result[i];
    constexpr float cap = std::bit_cast<float>(0x3f7ff972u);
    if (result[1] >= cap)
        result[1] = cap;
}
constexpr float InitialDistance = std::bit_cast<float>(0x7e967699u);
} // namespace

void BuildCollisionInstanceFrame(const CollisionQueryInstance& instance, float* frame, bool keepTranslation) {
    const auto* source = static_cast<const float*>(instance.transform);
    for (unsigned i = 0; i < 3; ++i)
        std::memcpy(frame + i, source + i, 4);
    frame[3] = 0;
    if (instance.flags & 3)
        math::CrossProduct_444dc0(source + 8, source, frame + 4);
    else {
        frame[4] = 0;
        frame[5] = 1;
        frame[6] = 0;
    }
    frame[7] = 0;
    for (unsigned i = 0; i < 3; ++i)
        std::memcpy(frame + 8 + i, source + 8 + i, 4);
    frame[11] = 0;
    if (keepTranslation)
        for (unsigned i = 0; i < 3; ++i)
            std::memcpy(frame + 12 + i, source + 12 + i, 4);
    else {
        frame[12] = 0;
        frame[13] = 0;
        frame[14] = 0;
    }
    frame[15] = 1;
}

// Native counterpart of 0x763BB0. Output is the last visited triangle on failure.
bool ScanCollisionStrip(unsigned filter, const float* point, const float* base, const std::byte* record,
                        void* output) {
    if (Read<std::uint16_t>(record, 0xe) & filter)
        return false;
    auto* face = static_cast<float*>(output);
    const int count = int(Read<std::uint16_t>(record, 6)) - 2;
    math::ExpandShortTriplesFromBaseBody(record, 0, base, face);
    const unsigned mask = Read<std::uint16_t>(record, 0xe);
    if (!(mask & 2))
        math::ExpandShortTriplesFromBaseBody(record, 0, base, face);
    bool negative = (mask & 1) != 0;
    for (int index = 0; index < count; ++index) {
        if (!(FaceFlags(face) & 8)) {
            const bool inside = mask & 2   ? math::PointInsideTriangleXZBody(point, face)
                                : negative ? math::PointInsideWindingNegativeBody(point, face)
                                           : math::PointInsideWindingPositiveBody(point, face);
            if (inside && !(filter & 0xff & FaceFlags(face))) {
                if (!(mask & 2))
                    return true;
                if (math::WithPrecision(
                        [&]<class Real>() { return Real(MinimumY(face)) < Real(point[1]) + Real(1); }))
                    return true;
            }
        }
        negative = !negative;
        if (index + 1 < count)
            ShiftTriangle(record, unsigned(index + 1), base, face);
    }
    return false;
}

// Native counterpart of 0x76C810. The answer remains in local mesh coordinates.
bool QueryCollisionStripUnderPoint(unsigned filter, const float* transform, const float* point,
                                   const float* base, const std::byte* record, float* nearest, void* output) {
    if (Read<std::uint16_t>(record, 0xe) & filter)
        return false;
    float face[12]{};
    bool found = false;
    unsigned winner = 0;
    float best = InitialDistance;
    math::ExpandShortTriplesFromBaseBody(record, 0, base, face);
    math::TransformPoint(face, transform, face);
    math::TransformPoint(face + 4, transform, face + 4);
    const int count = int(Read<std::uint16_t>(record, 6)) - 2;
    for (int index = 0; index < count; ++index) {
        math::TransformPoint(face + 8, transform, face + 8);
        if (math::PointInsideTriangleXZBody(point, face)) {
            float normal[3];
            FaceNormal(face, normal);
            const float difference = math::WithPrecision([&]<class Real>() {
                const Real height =
                    normal[1] == 0 ? Real(face[9])
                                   : Real(face[9]) - ((Real(point[2]) - Real(face[10])) * Real(normal[2]) +
                                                      (Real(point[0]) - Real(face[8])) * Real(normal[0])) /
                                                         Real(normal[1]);
                return Narrow(Real(point[1]) - height);
            });
            *nearest = difference;
            if (difference < best && difference > -1 && !(filter & 0xff & FaceFlags(face))) {
                best = difference;
                winner = unsigned(index);
                found = true;
            }
        }
        if (index + 1 < count)
            ShiftTriangle(record, unsigned(index + 1), base, face);
    }
    if (found)
        math::ExpandShortTriplesFromBaseBody(record, winner, base, output);
    *nearest = best;
    return found;
}

bool QueryInstancePoint(const CollisionQueryInstance& instance, const float* point, void* output,
                        float* distance, unsigned filter, unsigned flags) {
    (void)flags;
    float frame[16], local[3];
    BuildCollisionInstanceFrame(instance, frame, true);
    math::TransformPoint(point, frame, local);
    const auto* table = instance.geometry;
    if (!table || !Read<std::uint16_t>(table, 0))
        return false;
    const float halfX = Read<float>(instance.transform, 0xc), halfZ = Read<float>(instance.transform, 0x2c);
    if (local[0] > halfX || -halfX > local[0] || local[2] > halfZ || -halfZ > local[2])
        return false;
    float winner[12]{}, best = InitialDistance;
    bool found = false;
    for (unsigned index = 0; index < Read<std::uint16_t>(table, 0); ++index) {
        const auto* item = table + 0x10 + index * 0x10;
        const bool near = math::WithPrecision([&]<class Real>() {
            const Real dx = Real(Read<float>(item, 0)) - Real(local[0]);
            const Real dz = Real(Read<float>(item, 8)) - Real(local[2]);
            const Real radius = Real(Read<std::uint16_t>(item, 0xc)) * Real(1.0f / 16);
            return radius * radius > dz * dz + dx * dx;
        });
        if (!near)
            continue;
        float face[12]{};
        const float* base = reinterpret_cast<const float*>(item);
        const auto* record = table + 0x10 + Read<std::uint16_t>(item, 0xe);
        if (!ScanCollisionStrip(filter, local, base, record, face))
            continue;
        float normal[3];
        PublishUprightNormal(face, normal);
        const auto height = PlaneHeight(normal, face, local);
        const float difference =
            math::WithPrecision([&]<class Real>() { return Narrow(Real(local[1]) - Real(height)); });
        const bool accept = math::WithPrecision([&]<class Real>() {
            const Real edge = Real(MinimumY(face)) - Real(0.5f);
            return instance.flags & 1 ? edge > Real(local[1]) : edge < Real(local[1]);
        });
        if (accept && difference > 0 && difference < best) {
            std::memcpy(winner, face, sizeof winner);
            best = difference;
            *distance = difference;
            found = true;
        }
    }
    if (found)
        math::MakeWorldSpaceFace_763b40(output, winner, frame);
    return found;
}

bool QueryInstanceSegment(const CollisionQueryInstance& instance, const float* frame, const float* finish,
                          void* output, float* distance, unsigned filter, unsigned flags) {
    (void)flags;
    float own[16], inverseOwn[16], inverseFrame[16], product[16];
    BuildCollisionInstanceFrame(instance, own, true);
    std::memcpy(inverseOwn, own, sizeof own);
    math::InvertRigidTransformInPlace(inverseOwn);
    std::memcpy(inverseFrame, frame, sizeof inverseFrame);
    math::InvertRigidTransformInPlace(inverseFrame);
    math::MultiplyMatricesBuffered(inverseOwn, inverseFrame, product);
    const auto* table = instance.geometry;
    if (!table)
        return false;
    float start[3], end[3], delta[3], inverse;
    math::TransformPoint(frame + 12, own, start);
    math::TransformPoint(finish, own, end);
    math::geometry::SegmentDifferenceAndInverse(start, end, delta, &inverse);
    bool found = false;
    float best = InitialDistance, winner[12]{};
    for (unsigned index = 0; index < Read<std::uint16_t>(table, 0); ++index) {
        const auto* item = table + 0x10 + index * 0x10;
        const auto* base = reinterpret_cast<const float*>(item);
        const float radius = math::WithPrecision(
            [&]<class Real>() { return Narrow(Real(Read<std::uint16_t>(item, 0xc)) * Real(1.0f / 16)); });
        math::WithPrecision([&]<class Real>() {
            const Real wide = ((Real(base[2]) - Real(start[2])) * Real(delta[2]) +
                               (Real(base[1]) - Real(start[1])) * Real(delta[1]) +
                               (Real(base[0]) - Real(start[0])) * Real(delta[0])) *
                              Real(inverse);
            const float fraction = Narrow(wide);
            const float t = !(wide < Real(1)) ? 1.0f : fraction > 0 ? fraction : 0.0f;
            for (unsigned axis = 0; axis < 3; ++axis)
                end[axis] = Narrow(Real(t) * Real(delta[axis]) + Real(start[axis]));
        });
        if (!math::geometry::PointWithinRadiusStrict(base, end, radius))
            continue;
        const auto* record = table + 0x10 + Read<std::uint16_t>(item, 0xe);
        constexpr float zero[3]{};
        float hit, face[12]{};
        if (QueryCollisionStripUnderPoint(filter, product, zero, base, record, &hit, face) && hit > 0 &&
            hit < best) {
            std::memcpy(winner, face, sizeof winner);
            best = hit;
            *distance = hit;
            found = true;
        }
    }
    if (found)
        math::MakeWorldSpaceFace_763b40(output, winner, own);
    return found;
}
} // namespace nfs::world
