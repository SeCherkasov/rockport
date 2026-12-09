#pragma once
#include "game/car/suspension/direct_wheel_body.h"
#include "game/math/legacy/loaded_tyre.h"
namespace nfs::car {
struct ProgressiveWheelSetup : DirectWheelSetup {
    virtual const math::SimpleTyreContext& SimpleTyre(unsigned wheel) = 0;
    virtual const math::RacerTyreContext& RacerTyre(unsigned wheel) = 0;
    virtual math::Calculation TractionScale() = 0;
    virtual unsigned ExtraRideHeight() = 0;
    virtual const volatile float& ResponseRate() = 0;
};
struct WheelMotionRuntime : DirectWheelRuntime {
    virtual void Spin(const float* angularVelocity) = 0;
    virtual void ToWorld(float* vector) = 0;
    virtual void ToLocal(float* vector) = 0;
};
class WheelMotionBody final : public WheelMotionRuntime {
  public:
    WheelMotionBody(RigidBody& body, DirectWheelSetup& setup) : direct_(body, setup), body_(body) {}
    unsigned WheelCount() override { return direct_.WheelCount(); }
    WheelContactEnvironment& Contact(unsigned wheel) override { return direct_.Contact(wheel); }
    const math::TyreForceTables& Tyre(unsigned wheel) override { return direct_.Tyre(wheel); }
    float MinimumUpness() override { return direct_.MinimumUpness(); }
    void Resolve(const float* f, const float* t) override { direct_.Resolve(f, t); }
    void Lift(float d) override { direct_.Lift(d); }
    void Spin(const float*) override;
    void ToWorld(float*) override;
    void ToLocal(float*) override;

  private:
    DirectWheelBody direct_;
    RigidBody& body_;
};
struct ProgressiveWheelRuntime : WheelMotionRuntime {
    virtual const math::SimpleTyreContext& SimpleTyre(unsigned wheel) = 0;
    virtual const math::RacerTyreContext& RacerTyre(unsigned wheel) = 0;
    virtual math::Calculation TractionScale() = 0;
    virtual unsigned ExtraRideHeight() = 0;
    virtual const volatile float& ResponseRate() = 0;
};
class ProgressiveWheelBody final : public ProgressiveWheelRuntime {
  public:
    ProgressiveWheelBody(RigidBody& body, ProgressiveWheelSetup& setup)
        : direct_(body, setup), body_(body), setup_(setup) {}
    unsigned WheelCount() override { return direct_.WheelCount(); }
    WheelContactEnvironment& Contact(unsigned wheel) override { return direct_.Contact(wheel); }
    const math::TyreForceTables& Tyre(unsigned wheel) override { return direct_.Tyre(wheel); }
    float MinimumUpness() override { return direct_.MinimumUpness(); }
    void Resolve(const float* force, const float* torque) override { direct_.Resolve(force, torque); }
    void Lift(float delta) override { direct_.Lift(delta); }
    const math::SimpleTyreContext& SimpleTyre(unsigned wheel) override { return setup_.SimpleTyre(wheel); }
    const math::RacerTyreContext& RacerTyre(unsigned wheel) override { return setup_.RacerTyre(wheel); }
    math::Calculation TractionScale() override { return setup_.TractionScale(); }
    unsigned ExtraRideHeight() override { return setup_.ExtraRideHeight(); }
    const volatile float& ResponseRate() override { return setup_.ResponseRate(); }
    void Spin(const float*) override;
    void ToWorld(float*) override;
    void ToLocal(float*) override;

  private:
    DirectWheelBody direct_;
    RigidBody& body_;
    ProgressiveWheelSetup& setup_;
};
} // namespace nfs::car
