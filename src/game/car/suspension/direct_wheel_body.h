#pragma once
#include "game/car/suspension/suspension_wheel_forces.h"
namespace nfs::car {
struct RigidBody;
// The concrete dynamics receiver used by the direct suspension. Attribute,
// contact and wheel-list ownership stays with the supplied live setup.
class DirectWheelBody final : public DirectWheelRuntime {
  public:
    DirectWheelBody(RigidBody& body, DirectWheelSetup& setup) : body_(body), setup_(setup) {}
    unsigned WheelCount() override;
    WheelContactEnvironment& Contact(unsigned wheel) override;
    const math::TyreForceTables& Tyre(unsigned wheel) override;
    float MinimumUpness() override;
    void Resolve(const float* force, const float* torque) override;
    void Lift(float distance) override;

  private:
    RigidBody& body_;
    DirectWheelSetup& setup_;
};
} // namespace nfs::car
