#include "game/car/physics/collision_geometry.h"
#include "game/math/transforms/identity_transform.h"
#include "game/math/vectors/vector_constants.h"
#include "game/math/transforms/transform.h"
#include "game/car/physics/rigidbody_primitives.h"

#include "game/car/physics/vehicle_grid.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> T Capture(const T& cell) {
    return static_cast<const volatile T&>(cell);
}
}

RigidBodyPrimitive* RigidBodyPrimitive::Initialize(
    RigidBodyPrimitiveParameters parameters) {
    return InitializeArguments(parameters.dimensions, parameters.offset,
        parameters.surface, parameters.kind, parameters.orientation,
        parameters.flags, parameters.context);
}

RigidBodyPrimitive* RigidBodyPrimitive::InitializeArguments(
    const float* const& actualDimensions, const float* const& actualOffset,
    const unsigned* const& actualSurface, const unsigned& actualKind,
    const unsigned* const& actualOrientation, const unsigned& actualFlags,
    const unsigned* const& actualContext) {
    auto& output = static_cast<volatile RigidBodyPrimitive&>(*this);
    const auto* orientationSource = reinterpret_cast<const volatile Word*>(
        Capture(actualOrientation));
    for (unsigned i = 0; i != 4; ++i) output.orientation[i] = orientationSource[i];
    const auto* dimensionsSource = reinterpret_cast<const volatile Word*>(
        Capture(actualDimensions));
    for (unsigned i = 0; i != 3; ++i) output.dimensionWords[i] = dimensionsSource[i];
    output.kind = Capture(actualKind);
    const auto* offsetSource = reinterpret_cast<const volatile Word*>(Capture(actualOffset));
    for (unsigned i = 0; i != 3; ++i) output.offsetWords[i] = offsetSource[i];
    const auto* contextSource = reinterpret_cast<const volatile Word*>(Capture(actualContext));
    output.contextWord = contextSource[0];
    for (unsigned i = 0; i != 3; ++i) {
        output.previousCenterWords[i] = ::nfs::math::vectorConstants.ReadZeroVectorBits(i);
    }
    const unsigned flagsValue = Capture(actualFlags);
    const auto* surfaceSource = reinterpret_cast<const volatile Word*>(Capture(actualSurface));
    output.flags = flagsValue;
    output.surfaceCollection = surfaceSource[1];
    return this;
}

bool RigidBodyPrimitive::SetCollision(RigidBodyState* state, void* geometry) {
    void* body = state;
    return SetCollisionArguments(body, geometry);
}

bool RigidBodyPrimitive::SetCollisionArguments(void* const& actualState,
                                              void* const& actualGeometry) {
    auto* const state = static_cast<RigidBodyState*>(Capture(actualState));
    const auto& body = static_cast<const volatile RigidBodyState&>(*state);
    const auto& primitive = static_cast<const volatile RigidBodyPrimitive&>(*this);
    volatile float position[3];
    reinterpret_cast<const math::Matrix4*>(state->transform)->Rotate(
        offset, const_cast<float*>(position));
    const long double firstPosition = static_cast<long double>(position[0]) + body.position[0];
    const volatile unsigned initialKind = primitive.kind;
    position[0] = firstPosition;
    position[1] = static_cast<long double>(position[1]) + body.position[1];
    position[2] = static_cast<long double>(position[2]) + body.position[2];
    volatile float delta[3];
    delta[0] = static_cast<long double>(position[0]) - primitive.previousCenter[0];
    delta[1] = static_cast<long double>(position[1]) - primitive.previousCenter[1];
    delta[2] = static_cast<long double>(position[2]) - primitive.previousCenter[2];
    if (initialKind == 2) {
        void* const geometry = Capture(actualGeometry);
        DynamicsCollisionGeometry::ConfigureEntry(geometry,
            ::nfs::math::IdentityTransform(), const_cast<const float*>(position),
            dimensions, 2, const_cast<const float*>(delta));
    } else {
        float quaternion[4];
        float matrix[16];
        reinterpret_cast<const math::Quaternion*>(orientation)->Compose(
            *reinterpret_cast<const math::Quaternion*>(state),
            *reinterpret_cast<math::Quaternion*>(quaternion));
        reinterpret_cast<const math::Quaternion*>(quaternion)->WriteAffine(
            *reinterpret_cast<math::Matrix4*>(matrix));
        const unsigned freshKind = primitive.kind;
        void* const geometry = Capture(actualGeometry);
        DynamicsCollisionGeometry::ConfigureEntry(geometry, matrix, const_cast<const float*>(position),
            dimensions, __builtin_bit_cast(int, freshKind), const_cast<const float*>(delta));
    }
    return true;
}
}  // namespace nfs::car
