#include "game/world/collision/contact_pipeline.h"
#include "game/world/collision/collision_computations.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/native_transcendentals.h"
#include "game/math/vectors/vector_middle.h"
#include <bit>
#include <cstring>

namespace nfs::world {
namespace {
template <class Real> float Narrow(Real value) {
    volatile float slot = value;
    return slot;
}
float Read(const void* record, unsigned offset) {
    float value;
    std::memcpy(&value, static_cast<const std::byte*>(record) + offset, 4);
    return value;
}
float* Floats(auto& words) { return reinterpret_cast<float*>(words.data()); }
const float* Floats(const auto& words) { return reinterpret_cast<const float*>(words.data()); }
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
void FaceToward(const float* segment, CollisionContact& contact, bool diagonalOrder) {
    math::WithPrecision([&]<class Real>() {
        const float* p = Floats(contact.point);
        float* n = Floats(contact.normal);
        const Real x = Real(segment[0]) - p[0], y = Real(segment[1]) - p[1], z = Real(segment[2]) - p[2];
        const Real dot =
            diagonalOrder ? (Real(n[2]) * z + x * n[0]) + y * n[1] : (y * n[1] + z * n[2]) + x * n[0];
        if (dot < 0)
            for (unsigned i = 0; i < 3; ++i)
                n[i] = -n[i];
    });
}
float ContactDistance(const float* source, const CollisionContact& contact) {
    return math::WithPrecision([&]<class Real>() {
        const float* p = Floats(contact.point);
        const float z = Narrow(Real(source[2]) - p[2]), y = Narrow(Real(source[1]) - p[1]),
                    x = Narrow(Real(source[0]) - p[0]);
        return Narrow((Real(x) * x + Real(y) * y) + Real(z) * z);
    });
}
} // namespace
bool ProbeCollisionSegment(unsigned char filter, CollisionInstances instances,
                           std::span<const CollisionBarrier> barriers, const float* segment,
                           CollisionContact& result) {
    CollisionContact face{}, barrier{};
    face.point[3] = barrier.point[3] = face.normal[3] = barrier.normal[3] = 0x3f800000u;
    if (TakeNearestCrossedBarrier(filter, barriers, segment, barrier)) {
        math::WithPrecision([&]<class Real>() {
            const float* edge = Floats(barrier.barrier.points);
            float* normal = Floats(barrier.normal);
            const Real scale = edge[7];
            normal[0] = Narrow((Real(edge[6]) - edge[2]) * scale);
            normal[1] = normal[3] = 0;
            normal[2] = Narrow(-((Real(edge[4]) - edge[0]) * scale));
            const float* point = Floats(barrier.point);
            const Real dot =
                (Real(segment[0]) - point[0]) * normal[0] + (Real(segment[2]) - point[2]) * normal[2];
            if (dot < 0) {
                normal[0] = -normal[0];
                normal[2] = -normal[2];
            }
        });
        barrier.flags = 0;
        barrier.instance = nullptr;
        barrier.kind = 2;
    }
    if (!instances.empty()) {
        WWorldPos position{};
        position.field_34_bits = 0x3ccccccdu;
        FindClosestWorldFace(position, instances, segment, segment + 4);
        if (position.field_30_bits & 1u) {
            PublishUprightNormal(&position, Floats(face.normal));
            face.normal[3] = 0x3f800000u;
            float parameter;
            if (math::IntersectSegmentWithPlane(segment, segment + 4, &position, face.normal.data(),
                                                face.point.data(), &parameter)) {
                face.kind = 1;
                face.instance = nullptr;
                face.flags = 0;
                FaceToward(segment, face, true);
            }
        }
    }
    result.kind = 0;
    if (!face.kind && !barrier.kind)
        return false;
    const float a = face.kind ? ContactDistance(segment, face) : std::bit_cast<float>(0x749c31c8u);
    const float b = barrier.kind ? ContactDistance(segment, barrier) : std::bit_cast<float>(0x749c31c8u);
    result = a < b ? face : barrier;
    return result.kind != 0;
}
bool CollideBoxWithInstances(unsigned char filter, car::DynamicsCollisionGeometry& box,
                             CollisionInstances instances, CollisionResponder* responder, void* extra) {
    if (instances.empty())
        return false;
    // Four antipodal pairs, in the original 77AA30 order.
    constexpr float signs[32] = {-1, -1, 1, 1, 1,  1,  -1, 1, -1, 1,  1, 1, 1,  -1, -1, 1,
                                 1,  1,  1, 1, -1, -1, -1, 1, 1,  -1, 1, 1, -1, 1,  -1, 1};
    float centre[3], extents[3];
    std::memcpy(centre, &box, 12);
    std::memcpy(extents, reinterpret_cast<const std::byte*>(&box) + 0x90, 12);
    float corners[8][4];
    math::geometry::BuildBoxCorners(centre, extents, box.basis, signs, &corners[0][0]);
    float offset[3]{};
    bool answered = false;
    for (unsigned diagonal = 0; diagonal < 4; ++diagonal) {
        float ends[8]{};
        math::geometry::OffsetDiagonal(corners[2 * diagonal], corners[2 * diagonal + 1], offset, ends);
        CollisionContact contact{};
        if (!ProbeCollisionSegment(filter, instances, {}, ends, contact))
            continue;
        if (!responder)
            return true;
        float chosen[4];
        const float depth = math::geometry::ResolveDiagonalContact(ends, Floats(contact.point),
                                                                   Floats(contact.normal), chosen);
        contact.normal[3] = Bits(depth);
        if (responder->Respond(contact, chosen, extra))
            math::geometry::AccumulateContactOffset(offset, Floats(contact.normal),
                                                    std::bit_cast<float>(contact.normal[3]));
        answered = true;
    }
    return answered;
}
bool CollideBodyWithBarriers(unsigned char filter, car::DynamicsCollisionGeometry& body,
                             std::span<const CollisionBarrier> barriers, CollisionResponder* responder,
                             void* extra, bool always) {
    return math::WithPrecision([&]<class Real>() {
        bool hit = false;
        float block[22]{};
        block[6] = block[11] = block[16] = block[21] = 1;
        for (const auto& barrier : barriers) {
            if ((filter & static_cast<unsigned char>(barrier.points[3] >> 8)) != 0)
                continue;
            const float* edge = Floats(barrier.points);
            const float centreX = Narrow((Real(edge[0]) + edge[4]) * .5f),
                        centreY = Narrow((Real(edge[5]) + edge[1]) * .5f),
                        centreZ = Narrow((Real(edge[2]) + edge[6]) * .5f);
            const Real height = edge[7];
            block[15] = 0;
            block[14] = Narrow((Real(edge[6]) - edge[2]) * height);
            block[16] = Narrow(-((Real(edge[4]) - edge[0]) * height));
            const Real dx = Real(edge[0]) - edge[4], dz = Real(edge[2]) - edge[6];
            const float squared = Narrow(dz * dz + dx * dx);
            const Real length = Real(nfs::SquareRoot(math::Calculation(squared)));
            Real rise = Real(edge[1]) - edge[5];
            if (rise < 0)
                rise = -rise;
            block[0] = Narrow(length * .5f);
            block[10] = 0;
            block[11] = 1;
            block[1] = Narrow(rise * .5f);
            block[12] = 0;
            block[2] = 0;
            // Up cross flat normal, with the original float publication.
            block[6] = Narrow(Real(block[11]) * block[16] - Real(block[12]) * block[15]);
            block[7] = Narrow(Real(block[12]) * block[14] - Real(block[10]) * block[16]);
            block[8] = Narrow(Real(block[10]) * block[15] - Real(block[11]) * block[14]);
            block[3] = centreX;
            block[4] = centreY;
            block[5] = centreZ;
            float zeroMotion[3]{};
            car::DynamicsCollisionGeometry geometry;
            car::DynamicsCollisionGeometry::ConstructEntry(&geometry, block + 6, block + 3, block, 1,
                                                           zeroMotion);
            if (!car::DynamicsCollisionGeometry::FindIntersection(&body, &geometry, &body))
                continue;
            bool faces = true;
            if (always || (static_cast<unsigned char>(barrier.points[3] >> 8) & 0x10u) == 0) {
                const Real dot = (Real(block[16]) * Read(&body, 0x88) + Real(block[15]) * Read(&body, 0x84)) +
                                 Real(block[14]) * Read(&body, 0x80);
                faces = !(dot <= 0);
            }
            if (!faces)
                continue;
            hit = true;
            if (!responder)
                return true;
            const float depth = -Read(&body, 0xac);
            CollisionContact contact{};
            contact.kind = 2;
            contact.instance = nullptr;
            contact.barrier = barrier;
            std::memcpy(contact.normal.data(), reinterpret_cast<const std::byte*>(&body) + 0x80, 12);
            contact.normal[3] = Bits(depth);
            std::memcpy(contact.point.data(), reinterpret_cast<const std::byte*>(&body) + 0x70, 12);
            contact.point[3] = Bits(depth);
            const Real sink = -Real(Read(&body, 0xac));
            float push[3], position[3];
            push[0] = Narrow(sink * Read(&body, 0x80));
            std::memcpy(position, reinterpret_cast<const std::byte*>(&body) + 0x70, 12);
            push[1] = Narrow(sink * Read(&body, 0x84));
            push[2] = Narrow(sink * Read(&body, 0x88));
            if (body.unk_9e)
                for (unsigned i = 0; i < 3; ++i)
                    position[i] = Narrow(Real(position[i]) + push[i]);
            if (responder->Respond(contact, position, extra))
                math::AddIntoPositionAndTotal(&body, push);
        }
        return hit;
    });
}
} // namespace nfs::world
