
#include "game/car/suspension/suspension_wheel.h"
#if defined(__i386__)
#include "game/attrib/collections/collection_handle.h"
#include "game/math/legacy/rawmath.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#else
#include "game/car/suspension/wheel_contact_environment.h"
#endif
#include "game/math/calculation.h"
#include "game/math/legacy/rawmath.h"
#include <cstring>
#include <bit>

namespace nfs::math {
void TransformVector_401670(const void*, const void*, void*);
}
namespace nfs::car {
void NFS_THISCALL Rebind_66a4b0(void*, void**);
namespace {
using Vector = ChassisStateVector;
float Zero() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
#else
    return 0.0f;
#endif
}
float Half() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
#else
    return 0.5f;
#endif
}
struct __attribute__((may_alias)) BodyFrame {
    unsigned char orientation[0x30];
    Vector position;
};
static_assert(offsetof(BodyFrame, position) == 0x30);
const Vector& InputVector(const void* input) {
    return *static_cast<const Vector*>(input);
}
float RoundPosition(math::Calculation value) {
    volatile float result = static_cast<float>(value);
    return result;
}
#if defined(__i386__)
struct ContactSurface {
    SuspensionWheel* wheel;
    attrib::CollectionHandle handle;
    volatile bool armed = false;
};
void ReleaseContactSurface(void* payload) {
    auto& contact = *static_cast<ContactSurface*>(payload);
    if (contact.armed) {
        contact.armed = false;
        contact.handle.Release();
    }
}
void ApplyContactSurface(void* payload) {
    auto& contact = *static_cast<ContactSurface*>(payload);
    const unsigned key = contact.wheel->surfaceKey;
    attrib::CollectionHandle::BindSurfaceOrFallback(&contact.handle, reinterpret_cast<attrib::Collection*>(key));
    contact.armed = true;
    Rebind_66a4b0(contact.wheel, reinterpret_cast<void**>(&contact.handle));
    // Native clears its sole credit before the normal handle release.
    contact.armed = false;
    contact.handle.Release();
}
#endif
}
void SuspensionWheel::PublishPlacement(WheelPlacementArguments& arguments) {
    math::WithPrecision([&]<class Real>() {
    // Matrix is held across Transform; centre is captured after it, before
    // any position output. All pointed-to inputs remain aliasable wheel data.
    const auto& matrix = *static_cast<const BodyFrame*>(arguments.matrixOrSink.pointer);
    ::nfs::math::TransformVector_401670(&anchor, &matrix, &worldOffset);
    const auto& centre = InputVector(arguments.centreOrSpeedSquared.pointer);
    worldPosition.value[0] = RoundPosition(static_cast<Real>(matrix.position.value[0]) + worldOffset.value[0]);
    worldPosition.value[1] = RoundPosition(static_cast<Real>(matrix.position.value[1]) + worldOffset.value[1]);
    worldPosition.value[2] = RoundPosition(static_cast<Real>(matrix.position.value[2]) + worldOffset.value[2]);

    const Real dx = static_cast<Real>(worldOffset.value[0]) - centre.value[0];
    const Real dy = static_cast<Real>(worldOffset.value[1]) - centre.value[1];
    const Real dz = static_cast<Real>(worldOffset.value[2]) - centre.value[2];
    const auto& spin = InputVector(arguments.spin);
    const float spinY = spin.value[1];
    const Real firstZ = dz * spinY;
    const float spinZ = spin.value[2];
    const float crossX = RoundPosition(firstZ - dy * spinZ);
    const float nextSpinZ = spin.value[2];
    const Real firstX = dx * nextSpinZ;
    const float spinX = spin.value[0];
    const float crossY = RoundPosition(firstX - dz * spinX);
    const float nextSpinX = spin.value[0];
    const Real firstY = dy * nextSpinX;
    const float nextSpinY = spin.value[1];
    const float crossZ = RoundPosition(firstY - dx * nextSpinY);
    const auto& linear = InputVector(arguments.linearVelocity);
    const float pointX = RoundPosition(static_cast<Real>(crossX) + linear.value[0]);
    const float pointY = RoundPosition(static_cast<Real>(crossY) + linear.value[1]);
    const Real pointZWide = static_cast<Real>(crossZ) + linear.value[2];
    velocity.bits[0] = std::bit_cast<unsigned>(pointX);
    velocity.bits[1] = std::bit_cast<unsigned>(pointY);
    const float pointZ = RoundPosition(pointZWide);
    velocity.bits[2] = std::bit_cast<unsigned>(pointZ);
    worldPosition.value[0] = RoundPosition(static_cast<Real>(worldOffset.value[0]) + matrix.position.value[0]);
    worldPosition.value[1] = RoundPosition(static_cast<Real>(worldOffset.value[1]) + matrix.position.value[1]);
    worldPosition.value[2] = RoundPosition(static_cast<Real>(worldOffset.value[2]) + matrix.position.value[2]);

    const Real down = -(static_cast<Real>(pointY) * arguments.scaleOrHalfTravel.value);
    if (down > Zero()) {
        arguments.matrixOrSink.scalar.value = RoundPosition(down);
    } else {
        arguments.matrixOrSink.bits = 0u;
    }
    const Real squareZ = static_cast<Real>(pointZ) * pointZ;
    const Real squareX = static_cast<Real>(pointX) * pointX;
    arguments.centreOrSpeedSquared.scalar.value = RoundPosition(squareZ + squareX);
    const float speedSquared = arguments.centreOrSpeedSquared.scalar.value;
    const Real horizontal = static_cast<Real>(::nfs::math::SquareRootRaw(speedSquared));
    const float scale = arguments.scaleOrHalfTravel.value;
    const Real scaled = horizontal * scale;
    const float sink = arguments.matrixOrSink.scalar.value;
    const Real withSink = scaled + sink;
    const float extra = arguments.extra.value;
    const Real range = withSink + extra;
    const float travel = arguments.travel.value;
    arguments.scaleOrHalfTravel.value = RoundPosition(static_cast<Real>(travel) * Half());
    const float halfTravel = arguments.scaleOrHalfTravel.value;
    probeRange.value = RoundPosition(range < halfTravel ? range : static_cast<Real>(halfTravel));
    });
}
#if defined(__i386__)
unsigned char SuspensionWheel::PlaceContact(WheelPlacementArguments& arguments) {
    PublishPlacement(arguments);
    unsigned snap = 0;
    if (compression.value > Zero()) {
        if (arguments.snap.byte[0] != 0) snap = 1;
    }
    const unsigned mode = arguments.mode;
    // Existing physical WWorldPos boundary: five words, AL reply, RET20.
    using Probe = unsigned char NFS_THISCALL(void*, const void*, void*, unsigned, unsigned, unsigned);
    const unsigned char result = ::nfs::CodeAt<Probe>(0x00789cc0u)(
        this, &worldPosition, &groundNormal, snap, mode, 1u);
    ContactSurface contact;
    contact.wheel = this;
    platform::RunWithRuntimeCleanup(ApplyContactSurface, ReleaseContactSurface, &contact);
    return result;
}
#else
unsigned char SuspensionWheel::PlaceContact(WheelPlacementArguments& arguments,WheelContactEnvironment& environment) {
    PublishPlacement(arguments);
    const bool keep=compression.value>Zero() && arguments.snap.byte[0]!=0;
    world::WWorldPos position;
    // The numeric prefix is still shared with the physical wheel. The native
    // surface pointer is held separately, without changing the wheel's words.
    std::memcpy(&position,this,0x38);
    position.field_38=environment.surface;
    const auto* const bodyWorld=arguments.bodyWorld;
    const auto& scene=bodyWorld?*bodyWorld:*environment.scene;
    const bool result=world::UpdateWorldPosition(position,scene,
        const_cast<const float*>(worldPosition.value),const_cast<float*>(groundNormal.value),
        keep,bodyWorld!=nullptr,1);
    std::memcpy(this,&position,0x38);
    environment.surface=position.field_38;
    environment.surfaces->BindSurface(*this,environment.surface);
    return result;
}
#endif
} // namespace nfs::car
