#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/transforms/transform.h"
#include "game/car/physics/rigidbody_dynamics.h"

#include "game/car/physics/rigidbody.h"
#include "game/sim/clock.h"

namespace nfs::car {
namespace {
const float* ReadArgument(const float* const& argument) {
    return static_cast<const float* const volatile&>(argument);
}

using GetInterface = void* NFS_THISCALL(void*);
using SendEvent = void NFS_THISCALL(void*, unsigned, float, unsigned, unsigned);
struct __attribute__((may_alias)) OwnerTable {
    std::uintptr_t unknown_00;
    GetInterface* simable;
};
struct __attribute__((may_alias)) SimableTable {
    unsigned char unknown_00[29 * sizeof(void*)];
    GetInterface* eventSink;
};
struct __attribute__((may_alias)) EventSinkTable {
    unsigned char unknown_00[13 * sizeof(void*)];
    SendEvent* send;
};
static_assert(offsetof(OwnerTable, simable) == sizeof(void*));
static_assert(offsetof(SimableTable, eventSink) == 29 * sizeof(void*));
static_assert(offsetof(EventSinkTable, send) == 13 * sizeof(void*));
}

void RigidBody::Detach() {
    auto* const record = *static_cast<volatile RigidBody*>(this)->state;
    auto* const fields = static_cast<volatile RigidBodyState*>(record);
    if ((fields->collisionFlags & 2) == 0) return;
    fields->collisionFlags &= 0xfd;
    void* const owner = &Motion();
    const auto* const ownerTable =
        *reinterpret_cast<const volatile OwnerTable* const volatile*>(owner);
    void* const simable = ownerTable->simable(owner);
    const auto* const simableTable =
        *static_cast<const volatile SimableTable* const volatile*>(simable);
    void* const sink = simableTable->eventSink(simable);
    if (sink == nullptr) return;
    const auto* const sinkTable =
        *static_cast<const volatile EventSinkTable* const volatile*>(sink);
    volatile float time = sim::SimulationClock::ElapsedSeconds();
    sinkTable->send(sink, 0xc91b90d9u, time, 0, 2);
}

RigidBodyDynamicsState* RigidBodyDynamics::PrepareRecord() {
    auto* const record = *static_cast<volatile RigidBodyDynamics*>(this)->state;
    auto* const fields = static_cast<volatile RigidBodyDynamicsState*>(record);
    if (fields->modelingState == 2) return nullptr;
    fields->collisionFlags |= 0x40;
    fields->modelingState = 0;
    reinterpret_cast<RigidBody*>(reinterpret_cast<unsigned char*>(this) - offsetof(RigidBody, motionTable))->Detach();
    return record;
}

void RigidBodyDynamics::AddLinearForce(const float* force) {
    AddLinearForceArgument(force);
}
void RigidBodyDynamics::AddTorque(const float* torque) {
    AddTorqueArgument(torque);
}
void RigidBodyDynamics::AddForceAndTorque(const float* force, const float* torque) {
    AddForceAndTorqueArguments(force, torque);
}
void RigidBodyDynamics::AddMomentAt(const float* force, const float* point) {
    AddAtArguments(force, point, false);
}
void RigidBodyDynamics::AddForceAt(const float* force, const float* point) {
    AddAtArguments(force, point, true);
}

void RigidBodyDynamics::AddLinearForceArgument(const float* const& argument) {
    return math::WithPrecision([&]<class Real>() -> void {

    auto* const record = PrepareRecord();
    if (record == nullptr) return;
    auto* const fields = static_cast<volatile RigidBodyDynamicsState*>(record);
    const Real x = fields->linearAccumulator[0];
    const volatile float* const force = ReadArgument(argument);
    fields->linearAccumulator[0] = static_cast<float>(x + force[0]);
    fields->linearAccumulator[1] = static_cast<float>(static_cast<Real>(fields->linearAccumulator[1]) + force[1]);
    fields->linearAccumulator[2] = static_cast<float>(static_cast<Real>(fields->linearAccumulator[2]) + force[2]);

    });
}

void RigidBodyDynamics::AddTorqueArgument(const float* const& argument) {
    return math::WithPrecision([&]<class Real>() -> void {

    auto* const record = PrepareRecord();
    if (record == nullptr) return;
    auto* const fields = static_cast<volatile RigidBodyDynamicsState*>(record);
    const Real x = fields->angularAccumulator[0];
    const volatile float* const torque = ReadArgument(argument);
    fields->angularAccumulator[0] = static_cast<float>(x + torque[0]);
    fields->angularAccumulator[1] = static_cast<float>(static_cast<Real>(fields->angularAccumulator[1]) + torque[1]);
    fields->angularAccumulator[2] = static_cast<float>(static_cast<Real>(fields->angularAccumulator[2]) + torque[2]);

    });
}

void RigidBodyDynamics::AddForceAndTorqueArguments(const float* const& forceArgument,
                                                 const float* const& torqueArgument) {
    return math::WithPrecision([&]<class Real>() -> void {

    auto* const record = PrepareRecord();
    if (record == nullptr) return;
    auto* const fields = static_cast<volatile RigidBodyDynamicsState*>(record);
    const Real x = fields->linearAccumulator[0];
    const volatile float* const force = ReadArgument(forceArgument);
    fields->linearAccumulator[0] = static_cast<float>(x + force[0]);
    fields->linearAccumulator[1] = static_cast<float>(static_cast<Real>(fields->linearAccumulator[1]) + force[1]);
    const Real z = static_cast<Real>(fields->linearAccumulator[2]) + force[2];
    const volatile float* const torque = ReadArgument(torqueArgument);
    fields->linearAccumulator[2] = static_cast<float>(z);
    fields->angularAccumulator[0] = static_cast<float>(static_cast<Real>(torque[0]) + fields->angularAccumulator[0]);
    fields->angularAccumulator[1] = static_cast<float>(static_cast<Real>(fields->angularAccumulator[1]) + torque[1]);
    fields->angularAccumulator[2] = static_cast<float>(static_cast<Real>(fields->angularAccumulator[2]) + torque[2]);

    });
}

void RigidBodyDynamics::AddAtArguments(const float* const& forceArgument,
                                      const float* const& pointArgument,
                                      bool includeLinearForce) {
    return math::WithPrecision([&]<class Real>() -> void {

    auto* const record = PrepareRecord();
    if (record == nullptr) return;
    auto* const fields = static_cast<volatile RigidBodyDynamicsState*>(record);
    float turned[3];
    reinterpret_cast<const math::Matrix4*>(record->transform)->Rotate(centerOffset, turned);
    const Real centerX = static_cast<Real>(turned[0]) + fields->position[0];
    const volatile float* const point = ReadArgument(pointArgument);
    const Real centerY = static_cast<Real>(turned[1]) + fields->position[1];
    volatile float centerZ = static_cast<float>(static_cast<Real>(turned[2]) + fields->position[2]);
    volatile float armX = static_cast<float>(static_cast<Real>(point[0]) - centerX);
    const Real armY = static_cast<Real>(point[1]) - centerY;
    const Real pointZ = point[2];
    const volatile float* const force = ReadArgument(forceArgument);
    const Real armZ = pointZ - centerZ;
    volatile float momentX = static_cast<float>(armY * force[2] - armZ * force[1]);
    volatile float momentY = static_cast<float>(armZ * force[0] - static_cast<Real>(armX) * force[2]);
    volatile float momentZ = static_cast<float>(static_cast<Real>(armX) * force[1] - armY * force[0]);
    fields->angularAccumulator[0] = static_cast<float>(static_cast<Real>(momentX) + fields->angularAccumulator[0]);
    fields->angularAccumulator[1] = static_cast<float>(static_cast<Real>(momentY) + fields->angularAccumulator[1]);
    fields->angularAccumulator[2] = static_cast<float>(static_cast<Real>(momentZ) + fields->angularAccumulator[2]);
    if (includeLinearForce) {
        fields->linearAccumulator[0] = static_cast<float>(static_cast<Real>(force[0]) + fields->linearAccumulator[0]);
        fields->linearAccumulator[1] = static_cast<float>(static_cast<Real>(fields->linearAccumulator[1]) + force[1]);
        fields->linearAccumulator[2] = static_cast<float>(static_cast<Real>(fields->linearAccumulator[2]) + force[2]);
    }

    });
}
}  // namespace nfs::car
