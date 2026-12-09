#include "game/world/collision/world_queries.h"
#include "game/world/collision/collision_computations.h"
#include "game/world/collision/collision_contact.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/native_transcendentals.h"
#include <bit>
#include <cstring>

namespace nfs::world {
namespace {
template <class Real> float Narrow(Real value) {
    volatile float slot = value;
    return slot;
}
float* Floats(auto& words) { return reinterpret_cast<float*>(words.data()); }
const float* Floats(const auto& words) { return reinterpret_cast<const float*>(words.data()); }
template <class Real>
bool SegmentQuery(const WorldQueryScene& scene, unsigned char filter, const float* input,
                  CollisionContact& output, unsigned flags) {
    output.kind = 0;
    float segment[8];
    std::memcpy(segment, input, 32);
    const Real dx = Real(segment[0]) - segment[4], dy = Real(segment[1]) - segment[5],
               dz = Real(segment[2]) - segment[6];
    const float squared = Narrow((dz * dz + dx * dx) + dy * dy);
    const float length = Narrow(Real(nfs::SquareRoot(math::Calculation(squared))));
    if (length == 0)
        return false;
    if (length < 0x1.47ae14p-7f) {
        const Real x = Real(segment[4]) - segment[0], y = Real(segment[5]) - segment[1];
        const float z = Narrow(Real(segment[6]) - segment[2]);
        const float scale = Narrow(Real(0x1.47ae14p-7f) / length);
        const float scaledX = Narrow(x * scale);
        const Real scaledY = y * scale, scaledZ = Real(z) * scale;
        segment[4] = Narrow(Real(scaledX) + segment[0]);
        segment[5] = Narrow(scaledY + segment[1]);
        segment[6] = Narrow(scaledZ + segment[2]);
    }
    bool barrierHit = false;
    if ((flags & 2u) != 0 && TakeNearestCrossedEdge(filter, scene.instances, segment, output)) {
        std::memcpy(segment + 4, output.point.data(), 16);
        barrierHit = true;
    }
    if ((flags & 1u) != 0) {
        WWorldPos position{};
        position.field_34_bits = 0x3ccccccdu;
        FindClosestWorldFace(position, scene.instances, segment, segment + 4);
        if (position.field_30_bits & 1u) {
            CollisionContact face{};
            face.point[3] = 0x3f800000u;
            face.normal[3] = 0x3f800000u;
            face.kind = 1;
            PublishUprightNormal(&position, Floats(face.normal));
            float intersection;
            if (math::IntersectSegmentWithPlane(segment, segment + 4, &position, face.normal.data(),
                                                face.point.data(), &intersection)) {
                face.instance = nullptr;
                face.flags = 0;
                const float* point = Floats(face.point);
                const float* normal = Floats(face.normal);
                const Real dot =
                    ((Real(segment[1]) - point[1]) * normal[1] + (Real(segment[2]) - point[2]) * normal[2]) +
                    (Real(segment[0]) - point[0]) * normal[0];
                if (dot < 0)
                    for (unsigned i = 0; i < 3; ++i)
                        face.normal[i] = std::bit_cast<unsigned>(Narrow(-Real(Floats(face.normal)[i])));
                bool nearer = true;
                if (barrierHit) {
                    const float barrierDistance =
                        Narrow(Real(math::geometry::SquaredDistance(segment, Floats(output.point))));
                    nearer =
                        Real(math::geometry::SquaredDistance(segment, Floats(face.point))) < barrierDistance;
                }
                if (nearer)
                    output = face;
            }
        }
    }
    return output.kind != 0;
}
} // namespace
bool CheckWorldSegment(const WorldQueryScene& scene, unsigned char filter, const float* segment,
                       CollisionContact& contact, unsigned flags) {
    return math::WithPrecision(
        [&]<class Real>() { return SegmentQuery<Real>(scene, filter, segment, contact, flags); });
}
bool QuickWorldHeight(const WorldQueryScene& scene, const float* point, float* height, float* normal) {
    WWorldPos position{};
    position.field_34_bits = 0x3ccccccdu;
    FindWorldFaceAtPoint(position, scene.instances, point, true);
    if (!(position.field_30_bits & 1u))
        return false;
    float faceNormal[3];
    PublishUprightNormal(&position, faceNormal);
    *height = PlaneHeight(faceNormal, reinterpret_cast<const float*>(&position), point);
    if (normal)
        std::memcpy(normal, faceNormal, 12);
    return true;
}
bool WorldHeightAtPoint(const WorldQueryScene& scene, const float* point, float* height, float* normal) {
    if (QuickWorldHeight(scene, point, height, normal))
        return true;
    float segment[8];
    math::WithPrecision([&]<class Real>() {
        std::memcpy(segment, point, 12);
        std::memcpy(segment + 4, point, 12);
        segment[1] = Narrow(Real(segment[1]) - 2.0f);
        segment[5] = Narrow(Real(segment[5]) + 1000.0f);
        segment[3] = 1;
        segment[7] = 1;
    });
    CollisionContact collision{};
    CheckWorldSegment(scene, 0, segment, collision, 1);
    if (collision.kind != 1)
        return false;
    std::memcpy(height, collision.point.data() + 1, 4);
    if (normal) {
        unsigned words[3];
        std::memcpy(words, collision.normal.data(), 12);
        std::memcpy(normal, words, 12);
    }
    return true;
}
} // namespace nfs::world
