#include "game/car/suspension/progressive_wheel_body.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_motion.h"
namespace nfs::car {
void WheelMotionBody::Spin(const float* velocity) {
    // 0x696FF0, motion table +0x64: load the live state once and publish
    // three raw words in source order, retaining forward overlap semantics.
    using Word = unsigned __attribute__((may_alias));
    auto* const target =
        reinterpret_cast<volatile Word*>((*static_cast<volatile RigidBody*>(&body_)->state)->angularRate);
    const auto* const source = reinterpret_cast<const volatile Word*>(velocity);
    target[0] = source[0];
    target[1] = source[1];
    target[2] = source[2];
}
void WheelMotionBody::ToWorld(float* vector) { body_.Motion().TransformLocalVector(vector, 0); }
void WheelMotionBody::ToLocal(float* vector) { body_.Motion().TransformWorldPoint(vector, 0); }
} // namespace nfs::car

namespace nfs::car {
void ProgressiveWheelBody::Spin(const float* v) { WheelMotionBody(body_, setup_).Spin(v); }
void ProgressiveWheelBody::ToWorld(float* v) { WheelMotionBody(body_, setup_).ToWorld(v); }
void ProgressiveWheelBody::ToLocal(float* v) { WheelMotionBody(body_, setup_).ToLocal(v); }
} // namespace nfs::car
