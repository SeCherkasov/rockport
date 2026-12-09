#include "game/car/suspension/direct_wheel_body.h"
#include "game/car/physics/rigidbody.h"
#include "game/math/calculation.h"
namespace nfs::car {
unsigned DirectWheelBody::WheelCount() { return setup_.WheelCount(); }
WheelContactEnvironment& DirectWheelBody::Contact(unsigned wheel) { return setup_.Contact(wheel); }
const math::TyreForceTables& DirectWheelBody::Tyre(unsigned wheel) { return setup_.Tyre(wheel); }
float DirectWheelBody::MinimumUpness() { return setup_.MinimumUpness(); }
void DirectWheelBody::Resolve(const float* force, const float* torque) {
    body_.Dynamics().AddForceAndTorque(force, torque);
}
void DirectWheelBody::Lift(float distance) {
    // 0x006712E0, the motion table's +0x7c: one live double dereference,
    // incoming delta plus the current position, then a single F32 publication.
    auto* const state = *static_cast<volatile RigidBody*>(&body_)->state;
    math::WithPrecision([&]<class Real>() {
        volatile float result = Real(distance) + static_cast<volatile RigidBodyState*>(state)->position[1];
        static_cast<volatile RigidBodyState*>(state)->position[1] = result;
    });
}
} // namespace nfs::car
