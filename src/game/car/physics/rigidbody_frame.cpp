#include "game/math/calculation.h"
#if defined(__i386__)
#include "game/runtime/original_data/objects.h"
#endif
#if defined(__i386__)
#include "core/hook.h"
#endif
#include "game/math/transforms/transform.h"
#include "game/car/physics/rigidbody_frame.h"

#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_collisions.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "game/world/collision/wcollider.h"

namespace nfs::net {
bool NFS_THISCALL WWorldPos_Update(void*, void*, void*, void*, void*, int);
}

namespace nfs::car {
namespace {
#if defined(__x86_64__)
volatile unsigned char simulationStepActive = 0;
#endif
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using Float = float __attribute__((may_alias));
using Ready = unsigned char NFS_THISCALL(void*);
using Position = void* NFS_THISCALL(void*);
using UpdatePosition = bool NFS_THISCALL(void*, void*, void*, void*, void*, int);
struct __attribute__((may_alias)) FrameAcceleration {
    unsigned char unknown_00[0xf0];
    float value;
};
static_assert(offsetof(FrameAcceleration, value) == 0xf0);
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    const void* const table = *static_cast<void* const volatile*>(object);
    return *reinterpret_cast<Fn* const volatile*>(
        static_cast<const unsigned char*>(table) + (offset / 4) * sizeof(void*));
}
}

void RigidBody::BeginSimulationStep() {
#if defined(__i386__)
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009377CC)) = 1;
#else
    simulationStepActive = 1;
#endif
}

void RigidBody::EndSimulationStep() {
#if defined(__i386__)
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009377CC)) = 0;
#else
    simulationStepActive = 0;
#endif
}

// The native PushSP slot takes a pointer but does not read it.
#if defined(__i386__)
__attribute__((naked, noipa)) static void BeginSimulationStepEntry(void*) {
    asm volatile("movb $1, %0\n\tret"
        : "=m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009377CC))));
}

__attribute__((naked, noipa)) static void EndSimulationStepEntry() {
    asm volatile("movb $0, %0\n\tret"
        : "=m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009377CC))));
}

#endif

void RigidBodyFrameCycle::BeginFrame(unsigned integrationWord) {
    BeginFrameArgument(integrationWord);
}

void RigidBodyFrameCycle::BeginFrameArgument(const unsigned& integrationWord) {
    return math::WithPrecision([&]<class Real>() -> void {

    auto& body = static_cast<volatile RigidBody&>(body_);
    RigidBodyState* const record = *static_cast<RigidBodyState* volatile*>(body.state);
    auto& state = static_cast<volatile RigidBodyState&>(*record);
    const unsigned char initialModelingState = state.modelingState;
    state.participationFlags = static_cast<unsigned char>(state.participationFlags | 4u);
    if (initialModelingState != 2) {
        auto* const sentinel = reinterpret_cast<RigidBodyPrimitive*>(&body_.geometryList);
        auto* item = static_cast<RigidBodyPrimitive*>(body.geometryList.next);
        while (item != sentinel) {
            auto& primitive = static_cast<volatile RigidBodyPrimitive&>(*item);
            reinterpret_cast<const math::Matrix4*>(record->transform)->Rotate(
                item->offset, item->previousCenter);
            const Real positionX = state.position[0];
            const Real previousX = primitive.previousCenter[0];
            primitive.previousCenter[0] = positionX + previousX;
            const Real previousY = primitive.previousCenter[1];
            primitive.previousCenter[1] = previousY + state.position[1];
            const Real previousZ = primitive.previousCenter[2];
            primitive.previousCenter[2] = previousZ + state.position[2];
            item = primitive.next;
        }
        const unsigned word = static_cast<const volatile unsigned&>(integrationWord);
        Integrate(__builtin_bit_cast(float, word));
    }
    state.force[0] = 0;
    state.force[1] = 0;
    state.force[2] = 0;
    state.moment[0] = 0;
    state.moment[1] = 0;
    state.moment[2] = 0;
    if (state.modelingState != 0) return;
    const unsigned short marks = *reinterpret_cast<const volatile Half*>(&record->collisionFlags);
    state.status = marks;
    if ((marks & 2u) != 0) return;
    const auto* const policy = reinterpret_cast<const volatile FrameAcceleration*>(
        body.collisionPolicy);
    const Real acceleration = policy->value;
    const Real mass = state.mass;
    auto& forceY = *reinterpret_cast<volatile Float*>(&record->force[1]);
    const float priorForce = forceY;
    forceY = acceleration * mass + priorForce;
    });
}

#if defined(__i386__)
void RigidBodyFrameCycle::EndFrame(float timeStep) {
    EndFrameArgument(timeStep);
}

void RigidBodyFrameCycle::EndFrameArgument(const float& timeStep) {
    auto& body = static_cast<volatile RigidBody&>(body_);
    RigidBodyState* const record = *static_cast<RigidBodyState* volatile*>(body.state);
    auto& state = static_cast<volatile RigidBodyState&>(*record);
    if (state.modelingState == 0) {
        body_.UpdateCollider();
        state.collisionFlags = static_cast<unsigned char>(state.collisionFlags & 0xfbu);
        if (static_cast<const world::WCollider*>(body.worldCollider)->IsEmpty() == 0) {
            const Word timeStepWord = *reinterpret_cast<const volatile Word*>(&timeStep);
            RigidBodyCollisions(body_).CollideWorld(__builtin_bit_cast(float, timeStepWord));
        }
        ApplyDrag();
        const unsigned char ready = Slot<Ready>(&body_, 0x40)(&body_);
        state.participationFlags = static_cast<unsigned char>(state.participationFlags & 0xfbu);
        if (ready != 0) state.modelingState = 1;
        return;
    }
    void* const world = body.simable;
    Position* const getPosition = Slot<Position>(world, 0x4c);
    void* const position = getPosition(world);
    Named<UpdatePosition>(&net::WWorldPos_Update)(position, record->position,
        body_.worldDimensions, reinterpret_cast<void*>(1), nullptr, 1);
    state.participationFlags = static_cast<unsigned char>(state.participationFlags & 0xfbu);
}
#endif

}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x00699f90, nfs::car::BeginSimulationStepEntry);
NFS_DIAGNOSTIC_CODE(0x00699f90, nfs::car::BeginSimulationStepEntry);

NFS_BIND_CODE(0x00699fa0, nfs::car::EndSimulationStepEntry);
NFS_DIAGNOSTIC_CODE(0x00699fa0, nfs::car::EndSimulationStepEntry);

#endif
