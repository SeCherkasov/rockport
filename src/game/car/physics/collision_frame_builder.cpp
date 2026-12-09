#include "game/math/calculation.h"
#include "game/math/transforms/transform.h"
#include "game/car/physics/collision_frame_builder.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> T Capture(const T& value) {
    return static_cast<const volatile T&>(value);
}
void CopyVector(float* output, const float* input) {
    volatile Word* const to = reinterpret_cast<volatile Word*>(output);
    const volatile Word* const from = reinterpret_cast<const volatile Word*>(input);
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
}
// Borrowed motion interface. Reload the table for each call: callbacks may
// replace the source interface while the frame is being filled.
class CollisionFrameSource {
public:
    explicit CollisionFrameSource(void* object) : object_(object) {}
    const float* InertiaScale() const { return Table()->inertiaScale(object_); }
    const float* LocalCenter() const { return Table()->localCenter(object_); }
    const float* LinearVelocity() const { return Table()->linearVelocity(object_); }
    const float* AngularVelocity() const { return Table()->angularVelocity(object_); }
    const float* WorldOrigin() const { return Table()->worldOrigin(object_); }
    unsigned char Status() const { return Table()->status(object_); }
    math::Calculation Mass() const { return Table()->mass(object_); }
    const void* Basis() const { return Table()->basis(object_); }

private:
    using VectorMethod = const float* NFS_THISCALL(void*);
    using StatusMethod = unsigned char NFS_THISCALL(void*);
    using MassMethod = math::Calculation NFS_THISCALL(void*);
    using BasisMethod = const void* NFS_THISCALL(void*);
    struct Interface {
        VectorMethod* worldOrigin;
        void* unknown04;
        VectorMethod* angularVelocity;
        void* unknown0c;
        VectorMethod* linearVelocity;
        void* unknown14;
        BasisMethod* basis;
        void* unknown1c;
        void* unknown20;
        void* unknown24;
        VectorMethod* inertiaScale;
        MassMethod* mass;
        VectorMethod* localCenter;
        StatusMethod* status;
    };
    static_assert(offsetof(Interface, inertiaScale) == 10 * sizeof(void*));
    static_assert(offsetof(Interface, status) == 13 * sizeof(void*));
    const volatile Interface* Table() const {
        return *reinterpret_cast<Interface* volatile*>(object_);
    }
    void* object_;
};
}

void CollisionFrameBuilder::ClearVelocities() {
    volatile Word* const begin = reinterpret_cast<volatile Word*>(frame_.normalVelocity);
    for (unsigned i = 0; i != 6; ++i) begin[i] = 0;
}
void CollisionFrameBuilder::ClearResponse() {
    volatile Word* const begin = reinterpret_cast<volatile Word*>(frame_.normalImpulse);
    for (unsigned i = 0; i != 8; ++i) begin[i] = 0;
    static_cast<volatile CollisionFrame&>(frame_).responseStatus = 0;
}
void CollisionFrameBuilder::Finish(const void* basis) {
    return math::WithPrecision([&]<class Real>() -> void {

    // Forward word copy retains REP MOVSD overlap semantics.
    auto* const to = reinterpret_cast<volatile Word*>(frame_.basis);
    auto* const from = static_cast<const volatile Word*>(basis);
    for (unsigned i = 0; i != 16; ++i) to[i] = from[i];
    reinterpret_cast<const math::Matrix4*>(frame_.basis)->TransposeTo(
        *reinterpret_cast<math::Matrix4*>(frame_.inverseBasis));
    auto& frame = static_cast<volatile CollisionFrame&>(frame_);
    const float one =
#if defined(__i386__)
        *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
#else
        1.0f;
#endif
    frame.inverseMass = static_cast<Real>(one) / frame.velocityScale.value;

    });
}

CollisionFrame& CollisionFrameBuilder::FromValues(const void* basis, float mass,
    const float* inertiaScale, const float* localCenter,
    const float* linearVelocity, const float* angularVelocity, const float* worldOrigin) {
    return FromValueArguments(basis, mass, inertiaScale, localCenter,
                              linearVelocity, angularVelocity, worldOrigin);
}

CollisionFrame& CollisionFrameBuilder::FromValueArguments(
    const void* const& actualBasis, const float& actualMass,
    const float* const& actualInertia, const float* const& actualCenter,
    const float* const& actualLinear, const float* const& actualAngular,
    const float* const& actualOrigin) {
    CopyVector(frame_.inertiaScale, Capture(actualInertia));
    CopyVector(frame_.localCenter, Capture(actualCenter));
    CopyVector(frame_.linearVelocity.values, Capture(actualLinear));
    CopyVector(frame_.angularVelocity.values, Capture(actualAngular));
    const volatile Word* const origin =
        reinterpret_cast<const volatile Word*>(Capture(actualOrigin));
    volatile Word* const output = reinterpret_cast<volatile Word*>(frame_.worldOrigin);
    output[0] = origin[0];
    const Word second = origin[1];
    const Word mass = *reinterpret_cast<const volatile Word*>(&actualMass);
    output[1] = second;
    output[2] = origin[2];
    auto& frame = static_cast<volatile CollisionFrame&>(frame_);
    frame.inertiaDiagonal[0] = 1.0f;
    frame.inertiaDiagonal[1] = 1.0f;
    frame.inertiaDiagonal[2] = 1.0f;
    frame.velocityScale.word = mass;
    frame.sourceStatus = 0;
    frame.unknowncc = 0;
    ClearVelocities();
    const void* const basis = Capture(actualBasis);
    ClearResponse();
    Finish(basis);
    return frame_;
}

CollisionFrame& CollisionFrameBuilder::FromSource(void* source) {
    const CollisionFrameSource motion(source);
    CopyVector(frame_.inertiaScale, motion.InertiaScale());
    CopyVector(frame_.localCenter, motion.LocalCenter());
    CopyVector(frame_.linearVelocity.values, motion.LinearVelocity());
    CopyVector(frame_.angularVelocity.values, motion.AngularVelocity());
    CopyVector(frame_.worldOrigin, motion.WorldOrigin());
    auto& frame = static_cast<volatile CollisionFrame&>(frame_);
    frame.inertiaDiagonal[0] = 1.0f;
    frame.inertiaDiagonal[1] = 1.0f;
    frame.inertiaDiagonal[2] = 1.0f;
    frame.sourceStatus = motion.Status();
    frame.unknowncc = 0;
    frame.velocityScale.value = motion.Mass();
    ClearVelocities();
    ClearResponse();
    const void* const basis = motion.Basis();
    Finish(basis);
    return frame_;
}
}  // namespace nfs::car
