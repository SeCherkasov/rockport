#include "game/car/suspension/suspension_progressive_wheel_forces.h"
#include "game/car/suspension/progressive_wheel_body.h"
#include "game/car/suspension/ackerman.h"
#include "game/math/transforms/transform.h"
#include "game/math/calculation.h"
#include <bit>
#include "game/car/physics/world_collision_numerics.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_operations.h"
#include "game/math/legacy/lengthof.h"
#if defined(__x86_64__)
namespace nfs::car {
// 69F9C0: collision listener registered by SuspensionSimple's constructor.
// CollisionBody +98/+9C are forward/right (6710C0/6710A0).
// Inputs are the owner's current body getters; event kind2 is static world.
void SimpleWheelSuspension::OnCollision(const WorldCollisionEvent& event,
        const SimpleSuspensionCollisionContext& body) {
    if((event.flags&7u)!=2u)return;
    math::WithPrecision([&]<class Real>() {
        Real lateral=event.normal.values[1];
        if(lateral<0.f)lateral=-lateral;
        if(!(lateral<.1f)||!(collisionResponse==0.f))return;
        if(body.forward==nullptr||!(math::LengthOf_410180(event.normalVelocity.values)<7.5f))return;
        const float* const normal=event.normal.values;
        if(!(math::Dot3(normal,body.forward)<=0.f))return;
        float offset[3];
        math::Subtract3(event.point.values,body.position,offset);
        Real projected=Real(offset[2])*body.forward[2];
        projected=projected+Real(offset[1])*body.forward[1];
        projected=projected+Real(offset[0])*body.forward[0];
        // 69FAB1 stores F32 to the borrowed incoming record-pointer word.
        const float roundedProjection=projected;
        if(!(Real(body.dimensions[2])*.75f<roundedProjection))return;
        const Real direction=math::Dot3(normal,body.right);
        const float origin=direction>0.f?1.f:-1.f;
        collisionResponse=Real(origin)-direction;
    });
}
void SimpleWheelSuspension::BuildSteeringDirections(ChassisState& state, float* outFirst, float* outSecond) {
    math::WithPrecision([&]<class Real>() {
        const auto Narrow = [](math::Calculation value) {
            volatile float result = value;
            return result;
        };
        Real peak = state.brake.value;
        const float high = state.stopInput.value;
        if (high > peak)
            peak = high;
        const float remaining = Narrow(Real(1) - state.throttle.value);
        if (!(peak > remaining))
            peak = remaining;
        Real angle = peak * 15.f + 45.f;
        steeringDegrees = Narrow(angle);
        angle = angle * state.steering.value;
        if (state.chassisCode != 1)
            angle = angle * *steeringGain;
        const float turns = Narrow(angle * std::bit_cast<float>(0x3b360b61u));
        float outer[4], inner[4];
        ComputeAckerman(*axle, turns, &state, outer, inner);
        using Word = unsigned __attribute__((may_alias));
        const auto* a = reinterpret_cast<const volatile Word*>(inner);
        const auto* b = reinterpret_cast<const volatile Word*>(outer);
        auto* x = reinterpret_cast<volatile Word*>(outFirst);
        auto* y = reinterpret_cast<volatile Word*>(outSecond);
        const unsigned a0 = a[0], a1 = a[1];
        x[0] = a0;
        const unsigned a2 = a[2];
        x[1] = a1;
        x[2] = a2;
        const unsigned b0 = b[0], b1 = b[1];
        y[0] = b0;
        const unsigned b2 = b[2];
        y[1] = b1;
        const unsigned b3 = b[3];
        y[2] = b2;
        const unsigned a3 = a[3];
        steeringOuterWord = b3;
        steeringInnerWord = a3;
        // 0x6903C0: publish collision-induced steering only after the two
        // wheel directions. The body is borrowed again at the final sink.
        const float load = collisionResponse;
        if (load == 0)
            return;
        if (runtime->WheelCount() <= 2)
            return;
        if (!(state.throttle.value > 0))
            return;
        const Real scale = (Real(state.steering.value) * state.throttle.value) * .125f;
        if (Real(load) * scale < 0)
            return;
        const Real magnitude = load < 0 ? -Real(load) : Real(load);
        float vector[3]{0, Narrow(magnitude * scale), 0};
        math::TransformVector_401670(vector, &state, vector);
        vector[0] = Narrow(Real(vector[0]) + state.residualMotion.value[0]);
        vector[1] = Narrow(Real(vector[1]) + state.residualMotion.value[1]);
        vector[2] = Narrow(Real(vector[2]) + state.residualMotion.value[2]);
        runtime->Spin(vector);
    });
}
} // namespace nfs::car
#endif
