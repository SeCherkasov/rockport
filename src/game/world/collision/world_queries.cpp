#include "game/world/collision/world_queries.h"
#include "game/world/collision/collision_computations.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include <bit>
#include <cstdint>
#include <cstring>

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
void CopyFace(WWorldPos& position, const void* face) {
    for (unsigned i = 0; i < 12; ++i) {
        const unsigned word = Read<unsigned>(face, 4 * i);
        std::memcpy(reinterpret_cast<char*>(&position) + 4 * i, &word, 4);
    }
}
void Surface(WWorldPos& position, const void* surface) {
#if defined(__i386__)
    position.field_38 = reinterpret_cast<std::uintptr_t>(surface);
#else
    position.field_38 = surface;
#endif
}
void InstanceSurface(WWorldPos& position, const CollisionQueryInstance& instance) {
    Surface(position, instance.surfaces[position.field_2c]);
}
template <class Real>
bool NearestContact(WWorldPos& position, CollisionInstances instances, const float* point) {
    position.field_30_bits &= ~1u;
    bool hit = false, transformed = false;
    float best = 1e38f, frame[16], raised[3], lowered[3];
    for (const auto* instance : instances) {
        alignas(4) unsigned face[12];
        reinterpret_cast<unsigned char*>(face)[0x2c] = 0;
        reinterpret_cast<unsigned char*>(face)[0x2d] = 0;
        float candidate;
        if ((instance->flags & 3u) == 0) {
            if (!QueryInstancePoint(*instance, point, face, &candidate, 0, 3))
                continue;
            hit = true;
            if (!(candidate < best))
                continue;
            position.field_30_bits |= 1u;
            CopyFace(position, face);
            InstanceSurface(position, *instance);
            best = candidate;
        } else {
            if (!transformed) {
                std::memcpy(raised, point, 12);
                raised[1] = Narrow(Real(raised[1]) + ReadWorldPos34(&position));
                std::memcpy(lowered, point, 12);
                lowered[1] = Narrow(Real(point[1]) - 750.0f);
                MakeSegmentSpace(raised, lowered, frame);
                transformed = true;
            }
            if (!QueryInstanceSegment(*instance, frame, lowered, face, &candidate, 0, 3))
                continue;
            hit = true;
            const Real adjusted = Real(candidate) - ReadWorldPos34(&position);
            candidate = Narrow(adjusted);
            if (!(adjusted < best))
                continue;
            position.field_30_bits |= 1u;
            CopyFace(position, face);
            InstanceSurface(position, *instance);
            best = candidate;
        }
    }
    return hit;
}
template <class Real>
bool RefreshSpan(WWorldPos& position, std::span<const CollisionTriangleGroup> groups, const float* point,
                 bool keep) {
    ++position.field_32;
    const unsigned flags = position.field_30_bits;
    float probe[3];
    std::memcpy(probe, point, 12);
    const bool cached = (flags & 1u) != 0 && math::PointInsideTriangleXZBody(probe, &position);
    float best = 1e38f;
    if (!cached || !keep) {
        probe[1] = Narrow(Real(probe[1]) + ReadWorldPos34(&position));
        position.field_30_bits = flags & ~1u;
        bool taken = false;
        for (const auto& group : groups) {
            if (taken && (position.field_2d & 4u) == 0)
                break;
            for (const auto& triangle : group.triangles) {
                const void* face = triangle.words.data();
                if (!math::PointInsideTriangleXZBody(probe, face))
                    continue;
                float normal[3];
                PublishUprightNormal(face, normal);
                const Real plane = PlaneHeight(normal, static_cast<const float*>(face), probe);
                const Real difference = Real(probe[1]) - plane;
                if (!(difference < best && difference > -1.0f))
                    continue;
                position.field_30_bits |= 1u;
                best = Narrow(difference);
                CopyFace(position, face);
                Surface(position, triangle.surface);
                taken = true;
                if ((position.field_2d & 4u) == 0)
                    break;
            }
        }
    }
    return !cached;
}
} // namespace
bool FindClosestWorldFace(WWorldPos& position, CollisionInstances instances, const void* start,
                          const void* end) {
    ++position.field_32;
    position.field_30_bits &= ~1u;
    float frame[16];
    if (!MakeSegmentSpace(start, end, frame))
        return false;
    position.field_30_bits &= ~1u;
    float best = 1e38f;
    for (const auto* instance : instances) {
        alignas(4) unsigned face[12];
        reinterpret_cast<unsigned char*>(face)[0x2c] = 0;
        reinterpret_cast<unsigned char*>(face)[0x2d] = 0;
        float distance;
        if (!QueryInstanceSegment(*instance, frame, static_cast<const float*>(end), face, &distance, 0, 3) ||
            !(distance < best))
            continue;
        position.field_30_bits |= 1u;
        CopyFace(position, face);
        InstanceSurface(position, *instance);
        best = distance;
    }
    return false; // The original reports the hit through bit zero, always AL=0.
}
bool TakeNearestWorldContact(WWorldPos& position, CollisionInstances instances, const float* point) {
    return math::WithPrecision(
        [&]<class Real>() { return NearestContact<Real>(position, instances, point); });
}
bool RefreshWorldSpan(WWorldPos& position, std::span<const CollisionTriangleGroup> groups, const float* point,
                      bool keep) {
    return math::WithPrecision(
        [&]<class Real>() { return RefreshSpan<Real>(position, groups, point, keep); });
}
unsigned char FindWorldFaceAtPoint(WWorldPos& position, CollisionInstances instances, const float* point,
                                   bool keep) {
    ++position.field_32;
    float lifted[3];
    std::memcpy(lifted, point, 12);
    lifted[1] = math::WithPrecision(
        [&]<class Real>() { return Narrow(Real(lifted[1]) + ReadWorldPos34(&position)); });
    if ((position.field_30_bits & 1u) != 0 && math::PointInsideTriangleXZBody(lifted, &position) && keep)
        return 0;
    TakeNearestWorldContact(position, instances, lifted);
    return 1;
}
bool UpdateWorldPosition(WWorldPos& position, const WorldQueryScene& scene, const float* point, float* normal,
                         bool keep, bool useTriangleGroups, int commit) {
    const bool held = (position.field_30_bits & 1u) != 0;
    const bool hit = useTriangleGroups ? RefreshWorldSpan(position, scene.triangleGroups, point, keep)
                                       : FindWorldFaceAtPoint(position, scene.instances, point, keep) != 0;
    if ((position.field_30_bits & 1u) == 0) {
        Surface(position, scene.defaultSurface);
        if ((commit & 0xff) == 0 || !held) {
            normal[3] = -1;
            return false;
        }
        position.field_30_bits |= 1u;
    }
    if (hit) {
        if ((position.field_30_bits & 1u) != 0)
            PublishUprightNormal(&position, normal);
        else {
            normal[2] = 0;
            normal[0] = 0;
            normal[1] = 1;
        }
        normal[3] = 0;
    }
    math::WithPrecision([&]<class Real>() {
        const Real along =
            (Real(position.field_8) - point[2]) * normal[2] + (Real(position.field_4) - point[1]) * normal[1];
        normal[3] = Narrow(along + (Real(position.field_0) - point[0]) * normal[0]);
    });
    return true;
}
math::Calculation WorldPositionHeight(WWorldPos& position, const float* point) {
    if ((position.field_30_bits & 1u) == 0)
        return 0;
    float normal[3];
    PublishUprightNormal(&position, normal);
    return math::geometry::HeightAtPoint(reinterpret_cast<const float*>(&position), normal, point);
}
math::Calculation TopologyElevation(const WorldQueryScene& scene, const float* source, unsigned char* hit) {
    float point[3];
    point[0] = math::WithPrecision([&]<class Real>() { return Narrow(-Real(source[1])); });
    std::memcpy(point + 1, source + 2, 4);
    std::memcpy(point + 2, source, 4);
    WWorldPos position{};
    position.field_34_bits = 0x3ccccccdu;
    float normal[4];
    UpdateWorldPosition(position, scene, point, normal, true, false, 1);
    const auto flag = static_cast<unsigned char>(position.field_30_bits & 1u);
    if (hit)
        *hit = flag;
    return flag ? WorldPositionHeight(position, point) : math::Calculation(source[2]);
}
#if !defined(__i386__)
bool FindClosestFace_779310(WWorldPos& position, CollisionInstances instances, const void* start,
                            const void* end) {
    return FindClosestWorldFace(position, instances, start, end);
}
#endif

} // namespace nfs::world
