#include "game/car/physics/rigidbody.h"

#include "core/field.h"
#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/hook.h"
#endif
#include "game/car/physics/collision_frame.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Scalar = float __attribute__((may_alias));

unsigned char RecordFlags(const void* record) {
    return static_cast<const volatile unsigned char*>(record)[0x1c];
}

bool SubjectOwnsCollisionState(void* subject) {
    void* const part = static_cast<unsigned char*>(subject) +
        offsetof(RigidBody, articulationSecondaryTable);
    using Ask = bool NFS_THISCALL (*)(void*);
    const auto* table = *reinterpret_cast<Ask* const*>(part);
    return table[0x34 / 4](part);
}
}  // namespace

__attribute__((force_align_arg_pointer))
void NFS_THISCALL RigidBody::PublishCollisionStateEntry(
    RigidBody* body, void* subject, void* unread, CollisionFrame* output) {
    (void)unread;
    body->PublishCollisionState(subject, *output);
}

void RigidBody::PublishCollisionState(void* subject, CollisionFrame& output) {
    // 6982AF holds the record before asking the subject's embedded interface.
    const void* const record = *state;
    if (!SubjectOwnsCollisionState(subject)) {
        PublishCollisionValue(output, record);
    }
    PublishCollisionPolicy(output);
    // The scalar setter above can change the held record's flag byte.
    if ((RecordFlags(record) & 0x80u) != 0) {
        output.responseStatus = 1;
    }
}

void RigidBody::PublishCollisionValue(CollisionFrame& output, const void* record) {
    const BodyCollisionPolicy* const descriptor = collisionPolicy;
    if (descriptor->immobile != 0) {
        StoreWord(&output, offsetof(CollisionFrame, unknowncc), 0u);
        output.sourceStatus = 1;
    } else if ((RecordFlags(record) & 2u) != 0) {
        // Native FLD/FSTP m32: preserve the floating copy, not just its bits.
        *reinterpret_cast<volatile Scalar*>(&output.unknowncc) =
            collisionPublicationValue;
        output.sourceStatus = 1;
    }
}

void RigidBody::PublishCollisionPolicy(CollisionFrame& output) {
    return math::WithPrecision([&]<class Real>() -> void {
    const BodyCollisionPolicy* const descriptor = collisionPolicy;
    const volatile Word* const words = descriptor->inertiaWords;
    auto* const destination = reinterpret_cast<volatile Word*>(output.inertiaDiagonal);
    // Keep interleaved raw copies: output can overlap the descriptor or owner.
    destination[0] = words[0];
    destination[1] = words[1];
    destination[2] = words[2];

    const BodyCollisionPolicy* const again = collisionPolicy;
#if defined(__i386__)
    const float zero = *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
#else
    const float zero = 0.0f;
#endif
    if (again->collisionScale > zero) {
        // Native wide multiply followed by FSTP m32 into the setter argument.
        volatile float scaled = static_cast<Real>(output.velocityScale.value) *
                                again->collisionScale;
        output.SetMass(scaled);
    }
    });
}

}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x006982a0, nfs::car::RigidBody::PublishCollisionStateEntry);
NFS_DIAGNOSTIC_CODE(0x006982a0, nfs::car::RigidBody::PublishCollisionStateEntry);
#endif
