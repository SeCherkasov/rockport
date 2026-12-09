#pragma once
#include "game/car/vehicles/native_driving_vehicle.h"
#include <memory>
namespace nfs::attrib {struct NativeAttributeAccess;}
namespace nfs::car {
// Owns SimpleChopper's physical body and the three independent sheet caches.
class NativeHelicopterMotion final {
public:
    NativeHelicopterMotion();
    ~NativeHelicopterMotion();
    bool Initialize(const std::filesystem::path&,const attrib::NativeAttributeAccess&,
                    std::span<const unsigned char> track,std::string& error);
    bool Ready() const;
    void Place(const DrivingMatrix&);
    void BindCollisionWorld(const DrivingWorld&);
    void BeginFrame(float dt);
    bool OnDriving(const float* destination,float speed,const float* referenceVelocity,
                   const float* lookAt,const float* eye,const float* cameraDirection,std::string& error);
    void Simulate(float dt);
    const DrivingState& State() const;
    void ClearCollisionEvents();
    bool ResolveContact(NativeDrivingVehicle&);
    std::span<const WorldCollisionEvent> CollisionEvents() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
