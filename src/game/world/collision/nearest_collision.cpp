#include "game/world/collision/collision_contact.h"
#include "game/math/calculation.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/legacy/geometry_extra.h"
#include "game/math/transforms/transform.h"
#include <bit>
#include <cstdint>
#include <cstring>

namespace nfs::math {
#if !defined(__x86_64__)
void InvertRigidTransformInPlace(void*);
#endif
} // namespace nfs::math
namespace nfs::world {
namespace {
template <class T> T Read(const void* p, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset, sizeof value);
    return value;
}
template <class Real> float Narrow(Real value) {
    volatile float slot = value;
    return slot;
}
bool Between(const float* crossing, const void* edge) {
    const float a = Read<float>(edge, 4), b = Read<float>(edge, 20);
    return crossing[1] > (a < b ? a : b) && crossing[1] < (a > b ? a : b);
}
void CopyPoint(std::array<unsigned, 4>& point, const void* source) {
    for (unsigned i = 0; i < 4; ++i)
        point[i] = Read<unsigned>(source, 4 * i);
}
template <class Real>
bool NearestBarrier(unsigned char filter, std::span<const CollisionBarrier> barriers, const float* segment,
                    CollisionContact& contact) {
    contact.kind = 0;
    const CollisionBarrier* found = nullptr;
    float best = 1e38f;
    for (const auto& barrier : barriers) {
        if ((filter & Read<unsigned char>(barrier.points.data(), 0xd)) != 0)
            continue;
        float crossing[4];
        if (!math::IntersectSegmentsXZBody(segment, barrier.points.data(), crossing) ||
            !Between(crossing, barrier.points.data()))
            continue;
        const Real z = Real(crossing[2]) - segment[2], y = Real(crossing[1]) - segment[1],
                   x = Real(crossing[0]) - segment[0];
        const Real reach = (x * x + y * y) + z * z;
        if (!(reach < best))
            continue;
        best = Narrow(reach);
        CopyPoint(contact.point, crossing);
        found = &barrier;
    }
    if (found) {
        contact.barrier = *found;
        contact.kind = 2;
    }
    return contact.kind != 0;
}
template <class Real>
bool NearestEdge(unsigned char filter, CollisionInstances instances, const float* segment,
                 CollisionContact& contact) {
    const std::byte* foundEdge = nullptr;
    const CollisionQueryInstance* foundInstance = nullptr;
    float best = 1e38f, foundCrossing[4];
    for (const auto* instance : instances) {
        const auto* table = instance->geometry;
        if (!table)
            continue;
        const unsigned count = Read<std::uint16_t>(table, 4);
        if (!count)
            continue;
        float frame[16], local[8];
        BuildCollisionInstanceFrame(*instance, frame, true);
        math::TransformPoint(segment, frame, local);
        math::TransformPoint(segment + 4, frame, local + 4);
        const auto* edge = table + Read<std::uint16_t>(table, 2) + 16;
        for (unsigned i = 0; i < count; ++i, edge += 32) {
            if ((filter & Read<unsigned char>(edge, 0xd)) != 0)
                continue;
            float crossing[4];
            if (!math::IntersectSegmentsXZBody(local, edge, crossing) || !Between(crossing, edge))
                continue;
            const Real y = Real(crossing[1]) - local[1], z = Real(crossing[2]) - local[2],
                       x = Real(crossing[0]) - local[0];
            const Real reach = (x * x + z * z) + y * y;
            if (!(reach < best))
                continue;
            best = Narrow(reach);
            foundEdge = edge;
            foundInstance = instance;
            std::memcpy(foundCrossing, crossing, 16);
        }
    }
    contact.kind = 0;
    if (!foundEdge)
        return false;
    contact.kind = 2;
    contact.instance = foundInstance;
    contact.flags = (foundInstance->flags >> 1) & 1u;
    float inverse[16];
    BuildCollisionInstanceFrame(*foundInstance, inverse, true);
    math::InvertRigidTransformInPlace(inverse);
    float first[4], second[4];
    math::TransformPoint(reinterpret_cast<const float*>(foundEdge), inverse, first);
    math::TransformPoint(reinterpret_cast<const float*>(foundEdge + 16), inverse, second);
    for (unsigned i = 0; i < 3; ++i)
        contact.barrier.points[i] = Read<unsigned>(first, 4 * i);
    contact.barrier.points[3] = Read<unsigned>(foundEdge, 12);
    for (unsigned i = 0; i < 3; ++i)
        contact.barrier.points[4 + i] = Read<unsigned>(second, 4 * i);
    contact.barrier.points[7] = Read<unsigned>(foundEdge, 28);
    contact.barrier.surface = foundInstance->surfaces[Read<unsigned char>(foundEdge, 12)];
    contact.barrier.distanceBits = std::bit_cast<unsigned>(best);
    float worldCrossing[4] = {0, 0, 0, 1};
    math::TransformPoint(foundCrossing, inverse, worldCrossing);
    CopyPoint(contact.point, worldCrossing);
    contact.point[3] = 0x3f800000u;
    const Real scale = Read<float>(contact.barrier.points.data(), 28);
    const float nx = Narrow((Real(Read<float>(contact.barrier.points.data(), 24)) -
                             Read<float>(contact.barrier.points.data(), 8)) *
                            scale);
    const float nz = Narrow(-((Real(Read<float>(contact.barrier.points.data(), 16)) -
                               Read<float>(contact.barrier.points.data(), 0)) *
                              scale));
    contact.normal[0] = std::bit_cast<unsigned>(nx);
    contact.normal[1] = 0;
    contact.normal[2] = std::bit_cast<unsigned>(nz);
    contact.normal[3] = 0;
    const Real dot = (Real(segment[0]) - Read<float>(contact.point.data(), 0)) * nx +
                     (Real(segment[2]) - Read<float>(contact.point.data(), 8)) * nz;
    if (dot < 0) {
        contact.normal[0] = std::bit_cast<unsigned>(Narrow(-Real(nx)));
        contact.normal[2] = std::bit_cast<unsigned>(Narrow(-Real(nz)));
    }
    return true;
}
} // namespace
bool TakeNearestCrossedBarrier(unsigned char filter, std::span<const CollisionBarrier> barriers,
                               const float* segment, CollisionContact& contact) {
    return math::WithPrecision(
        [&]<class Real>() { return NearestBarrier<Real>(filter, barriers, segment, contact); });
}
bool TakeNearestCrossedEdge(unsigned char filter, CollisionInstances instances, const float* segment,
                            CollisionContact& contact) {
    return math::WithPrecision(
        [&]<class Real>() { return NearestEdge<Real>(filter, instances, segment, contact); });
}
} // namespace nfs::world
