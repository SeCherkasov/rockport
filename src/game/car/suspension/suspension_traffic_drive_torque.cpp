#include "game/car/suspension/suspension_drive_torque_internal.h"

namespace nfs::car {
using namespace drive_torque;
namespace {
void AddWheelTorque(Wheel& wheel, float amount, float blend, bool front) {
    math::WithPrecision([&]<class Real>() {
        const auto Wide = [](float value) -> Real { return value; };
        if (!(Wide(wheel.compression.value) > Wide(Zero()))) return;
        // The native multiply is conditional on this wheel's compression and
        // stays wide until the final torque publication, independently per wheel.
        const Real torque = front ? (Wide(One()) - blend) * amount
                                  : Wide(amount) * blend;
        const Real magnitude = torque < Wide(Zero()) ? -torque : torque;
        if (!(magnitude >= Wide(Zero()))) return;
        wheel.driveTorque.value = Narrow(Wide(Half()) * torque + wheel.driveTorque.value);
    });
}
}

void TrafficDriveTorque::Distribute() {
    math::WithPrecision([&]<class Real>() {
        const auto Wide = [](float value) -> Real { return value; };
        void* const source = transmission;
        if (source == nullptr) return;
        const float amount = ReadDriveTorque(source);
        if (Wide(amount) == Wide(Zero())) return;
        Attributes* const tuning = attributes;
        const float blend = tuning->torqueSplit.value;
        AddWheelTorque(*wheels[0], amount, blend, true);
        AddWheelTorque(*wheels[1], amount, blend, true);
        AddWheelTorque(*wheels[2], amount, blend, false);
        AddWheelTorque(*wheels[3], amount, blend, false);
    });
}

void NFS_THISCALL TrafficDriveTorque::DistributeEntry(void* self, void*) {
    static_cast<TrafficDriveTorque*>(self)->Distribute();
}
}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x0069ee90, nfs::car::TrafficDriveTorque::DistributeEntry);
NFS_DIAGNOSTIC_CODE(0x0069ee90, nfs::car::TrafficDriveTorque::DistributeEntry);

#endif
