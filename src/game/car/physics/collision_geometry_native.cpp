#if defined(__x86_64__)
#include "game/car/physics/collision_geometry.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "game/car/physics/vehicle_grid.h"
#include "game/math/calculation.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/native_transcendentals.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/transforms/identity_transform.h"
#include "game/math/transforms/transform.h"
#include "game/math/vectors/vector_constants.h"
#include <bit>
#include <initializer_list>

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
void Copy3(volatile unsigned& x, volatile unsigned& y, volatile unsigned& z, const void* source) {
    const auto* input = static_cast<const volatile Word*>(source);
    x = input[0];
    y = input[1];
    z = input[2];
}
template <class Real>
void ScaleRow(DynamicsCollisionGeometry::Row& basis, DynamicsCollisionGeometry::Row& scaled, Real scale,
              const unsigned* source) {
    Copy3(basis.x, basis.y, basis.z, source);
    scaled.x = std::bit_cast<unsigned>(static_cast<float>(scale * std::bit_cast<float>(basis.x)));
    scaled.y = std::bit_cast<unsigned>(static_cast<float>(scale * std::bit_cast<float>(basis.y)));
    scaled.z = std::bit_cast<unsigned>(static_cast<float>(scale * std::bit_cast<float>(basis.z)));
}
// 48BF50, including the original three writes to point.x in the zero arm.
bool SphereContact(const DynamicsCollisionGeometry& first, const DynamicsCollisionGeometry& second,
                   DynamicsCollisionGeometry& output) {
    return math::WithPrecision([&]<class Real>() -> bool {
        auto* point = reinterpret_cast<float*>(output.unk_70);
        auto* normal = reinterpret_cast<float*>(output.unk_80);
        const auto centre = [](const DynamicsCollisionGeometry& value, unsigned axis) {
            const auto* words = reinterpret_cast<const volatile Word*>(&value.centre);
            return std::bit_cast<float>(words[axis]);
        };
        float delta[3];
        for (unsigned i = 0; i != 3; ++i)
            delta[i] = Real(centre(first, i)) - centre(second, i);
        const float square =
            Real(delta[1]) * delta[1] + Real(delta[2]) * delta[2] + Real(delta[0]) * delta[0];
        const float distance = SquareRoot(square);
        const float sum = Real(std::bit_cast<float>(first.extentX)) + std::bit_cast<float>(second.extentX);
        if (distance == 0) {
            normal[0] = 0;
            normal[1] = -1;
            normal[2] = 0;
            point[0] = centre(first, 0);
            point[0] = Real(std::bit_cast<float>(first.extentX)) + centre(first, 1);
            point[0] = centre(first, 2);
            output.unk_ac = std::bit_cast<unsigned>(-std::bit_cast<float>(first.extentX));
        } else {
            if (!(distance < sum))
                return false;
            math::PublishUnitVector_40feb0(delta, normal);
            const float depth = Real(distance) - sum;
            output.unk_ac = std::bit_cast<unsigned>(depth);
            const float reach = Real(depth) + std::bit_cast<float>(second.extentX);
            for (unsigned i = 0; i != 3; ++i)
                point[i] = Real(reach) * normal[i] + centre(second, i);
        }
        if (&first != &output) {
            normal[0] = Real(normal[0]) * -1;
            output.unk_9e = 0;
            normal[1] = Real(normal[1]) * -1;
            normal[2] = Real(normal[2]) * -1;
        } else
            output.unk_9e = 1;
        return true;
    });
}
} // namespace

// 487690/4876F0/48B5A0 retain their scalar geometry layout. Only the i686
// entries borrow incoming DWORD pointer cells and preserve ECX in assembly.
void* DynamicsCollisionGeometry::ResetEntry(void* self) {
    static_cast<DynamicsCollisionGeometry*>(self)->shape = 0;
    return self;
}
void DynamicsCollisionGeometry::ConfigureEntry(void* self, const float* matrix, const float* position,
                                               const float* extents, int selected, const float* motion) {
    auto& output = *static_cast<DynamicsCollisionGeometry*>(self);
    math::WithPrecision([&]<class Real>() {
        output.shape = static_cast<unsigned short>(selected);
        if (selected == 1) {
            Copy3(output.centre.x, output.centre.y, output.centre.z, position);
            Copy3(output.extentX, output.extentY, output.extentZ, extents);
            Copy3(output.motionX, output.motionY, output.motionZ, motion);
            const Real x = std::bit_cast<float>(output.extentX);
            const auto* source = reinterpret_cast<const unsigned*>(matrix);
            ScaleRow(output.basis[0], output.scaledBasis[0], x, source);
            const unsigned heldY = source[4];
            const Real y = std::bit_cast<float>(output.extentY);
            output.basis[1].x = heldY;
            output.basis[1].y = source[5];
            output.basis[1].z = source[6];
            output.scaledBasis[1].x =
                std::bit_cast<unsigned>(static_cast<float>(y * std::bit_cast<float>(output.basis[1].x)));
            output.scaledBasis[1].y =
                std::bit_cast<unsigned>(static_cast<float>(y * std::bit_cast<float>(output.basis[1].y)));
            output.scaledBasis[1].z =
                std::bit_cast<unsigned>(static_cast<float>(y * std::bit_cast<float>(output.basis[1].z)));
            const unsigned heldZ = source[8];
            const Real z = std::bit_cast<float>(output.extentZ);
            output.basis[2].x = heldZ;
            output.basis[2].y = source[9];
            output.basis[2].z = source[10];
            output.scaledBasis[2].x =
                std::bit_cast<unsigned>(static_cast<float>(z * std::bit_cast<float>(output.basis[2].x)));
            output.scaledBasis[2].y =
                std::bit_cast<unsigned>(static_cast<float>(z * std::bit_cast<float>(output.basis[2].y)));
            output.scaledBasis[2].z =
                std::bit_cast<unsigned>(static_cast<float>(z * std::bit_cast<float>(output.basis[2].z)));
        } else if (selected == 2) {
            for (auto* rows : {output.basis, output.scaledBasis}) {
                for (unsigned i = 0; i != 3; ++i) {
                    rows[i].x = math::vectorConstants.ReadIdentityQuaternionWord(0);
                    rows[i].y = math::vectorConstants.ReadIdentityQuaternionWord(1);
                    rows[i].z = math::vectorConstants.ReadIdentityQuaternionWord(2);
                    rows[i].unk_0c = math::vectorConstants.ReadIdentityQuaternionWord(3);
                }
            }
            const auto* words = reinterpret_cast<const volatile Word*>(position);
            const unsigned x = words[0], y = words[1], z = words[2];
            output.centre.x = x;
            output.centre.y = y;
            output.centre.z = z;
            output.centre.unk_0c = 0x3f800000u;
            Real radius = extents[2];
            if (Real(extents[1]) > radius)
                radius = extents[1];
            if (Real(extents[0]) > radius)
                radius = extents[0];
            output.extentZ = std::bit_cast<unsigned>(static_cast<float>(radius));
            output.extentY = std::bit_cast<unsigned>(static_cast<float>(radius));
            output.extentX = std::bit_cast<unsigned>(static_cast<float>(radius));
            Copy3(output.motionX, output.motionY, output.motionZ, motion);
        } else {
            output.shape = 0;
        }
        output.ResetDerivedState();
    });
}
void* DynamicsCollisionGeometry::ConstructEntry(void* self, const float* matrix, const float* position,
                                                const float* extents, int shape, const float* motion) {
    ConfigureEntry(self, matrix, position, extents, shape, motion);
    return self;
}
void DynamicsCollisionGeometry::ResetDerivedState() {
    unk_8c = 0;
    unk_7c = 0;
    unk_9e = 0;
    unk_ac = 0xc7c35000u;
}

// 48C100: the 3x3 table contains box/box, reversed sphere/box,
// sphere/box and sphere/sphere. The output can alias either argument.
unsigned char DynamicsCollisionGeometry::FindIntersection(void* first, void* second, void* record) {
    auto& output = *static_cast<DynamicsCollisionGeometry*>(record);
    output.ResetDerivedState();
    const unsigned row = static_cast<DynamicsCollisionGeometry*>(first)->shape;
    const unsigned column = static_cast<DynamicsCollisionGeometry*>(second)->shape;
    switch (row * 3u + column) {
    case 4:
        return math::geometry::CollideBoxBox(first, second, record);
    case 5:
        return math::geometry::CollideSphereBox(second, first, record);
    case 7:
        return math::geometry::CollideSphereBox(first, second, record);
    case 8:
        return SphereContact(*static_cast<DynamicsCollisionGeometry*>(first),
                             *static_cast<DynamicsCollisionGeometry*>(second), output);
    default:
        return 0;
    }
}

// 68B8B0: previous centers are those recorded by BeginFrame, so the same
// primitive supplies both its current world frame and its swept motion.
bool RigidBodyPrimitive::SetCollision(RigidBodyState* state, void* geometry) {
    return math::WithPrecision([&]<class Real>() -> bool {
        const auto& body = static_cast<const volatile RigidBodyState&>(*state);
        const auto& primitive = static_cast<const volatile RigidBodyPrimitive&>(*this);
        float position[3];
        reinterpret_cast<const math::Matrix4*>(state->basis)->Rotate(offset, position);
        const Real firstPosition = Real(position[0]) + body.position[0];
        const unsigned initialKind = primitive.kind;
        position[0] = firstPosition;
        position[1] = Real(position[1]) + body.position[1];
        position[2] = Real(position[2]) + body.position[2];
        float delta[3];
        delta[0] = Real(position[0]) - primitive.previousCenter[0];
        delta[1] = Real(position[1]) - primitive.previousCenter[1];
        delta[2] = Real(position[2]) - primitive.previousCenter[2];
        if (initialKind == 2) {
            DynamicsCollisionGeometry::ConfigureEntry(geometry, math::IdentityTransform(), position,
                                                      dimensions, 2, delta);
        } else {
            float quaternion[4], matrix[16];
            reinterpret_cast<const math::Quaternion*>(orientation)
                ->Compose(*reinterpret_cast<const math::Quaternion*>(state),
                          *reinterpret_cast<math::Quaternion*>(quaternion));
            reinterpret_cast<const math::Quaternion*>(quaternion)
                ->WriteAffine(*reinterpret_cast<math::Matrix4*>(matrix));
            const unsigned kind = primitive.kind;
            DynamicsCollisionGeometry::ConfigureEntry(geometry, matrix, position, dimensions,
                                                      std::bit_cast<int>(kind), delta);
        }
        return true;
    });
}
bool SetCollision_68b8b0(void* primitive, void* state, void* geometry) {
    return static_cast<RigidBodyPrimitive*>(primitive)->SetCollision(static_cast<RigidBodyState*>(state),
                                                                     geometry);
}
} // namespace nfs::car
#endif
