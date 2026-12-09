#include "game/car/vehicles/vehicle_speed.h"
#include "game/math/scalar/tableangle.h"

namespace nfs::car {
void UpdateVehicleSpeed(VehicleSpeedOutput output, VehicleSpeedSource* source) {
    if (source == nullptr) {
        // 0x00669230 clears the vector before angle and the two speeds.
        output.velocity[0] = 0.0f;
        output.velocity[1] = 0.0f;
        output.velocity[2] = 0.0f;
        output.slipAngle = 0.0f;
        output.signedSpeed = 0.0f;
        output.absoluteSpeed = 0.0f;
        return;
    }
    math::WithPrecision([&]<class Real>() {
        const float* forward = source->Forward();
        using Word = unsigned __attribute__((may_alias));
        auto* const out = reinterpret_cast<volatile Word*>(output.velocity);
        auto* const in = reinterpret_cast<const volatile Word*>(forward);
        for (unsigned index = 0; index < 3; ++index) out[index] = in[index];
        source->PublishVelocity(output.velocity);
        float side = output.velocity[2];
        if (side < 0.0f) side = -side;
        output.slipAngle = math::TableAngleScrubbed(output.velocity[0], side);
        output.signedSpeed = source->Speed();
        forward = source->Forward();
        const float* const other = source->PartForward();
        const Real dot = (Real(other[2]) * forward[2] +
                          Real(other[1]) * forward[1]) +
                          Real(forward[0]) * other[0];
        if (dot < 0.0f) output.signedSpeed = -output.signedSpeed;
        float speed = output.signedSpeed;
        if (speed < 0.0f) speed = -speed;
        output.absoluteSpeed = speed;
    });
}

void VehicleSpeedState::Update(VehicleSpeedSource* source) {
    UpdateVehicleSpeed({signedSpeed, absoluteSpeed, slipAngle, velocity}, source);
}
}  // namespace nfs::car
