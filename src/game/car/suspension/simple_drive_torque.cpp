#if defined(__x86_64__)
#include "game/car/suspension/simple_drive_torque.h"
#include "game/car/suspension/chassis_state.h"
#include "core/hook.h"
namespace nfs::car {
void SimpleDriveTorque::Distribute(ChassisState& state) {
    auto* owner = input;
    if (!owner)
        return;
    math::WithPrecision([&]<class Real>() {
        const Real reading = owner->table->read(owner);
        volatile float sample = reading;
        const bool negative = reading < Real(0);
        Real magnitude = sample;
        if (negative)
            magnitude = -magnitude;
        if (magnitude <= Real(1e-6f))
            return;
        const float fraction = attributes->frontFraction;
        const Real front = Real(fraction) * Real(sample);
        const unsigned control = state.controlFlags & 1u;
        volatile float nearShare = front;
        unsigned char mark = control != 0;
        if (!mark && static_cast<short>(state.optionalCode) <= 3 && state.throttle.value > 0.5f)
            mark = 1;
        Real scale = state.optionalScale.value;
        scale *= state.optionalAmount.value;
        if (control)
            scale *= Real(0.25f);
        auto push = [&](unsigned index, const volatile float& share, bool last) {
            auto* wheel = wheels[index];
            if (!(wheel->support.value > 0.0f))
                return;
            if (wheel->torqueLocked == 0) {
                const Real impulse = Real(share) * Real(0.5f);
                wheel->torque.value = impulse + wheel->torque.value;
            }
            if (last) {
                const Real next = scale * Real(wheel->traction.value);
                wheel->marked = mark;
                wheel->traction.value = next;
            } else {
                wheel->marked = mark;
                wheel->traction.value = scale * Real(wheel->traction.value);
            }
        };
        if (nearShare != 0.0f) {
            push(0, nearShare, false);
            push(1, nearShare, false);
        }
        volatile float rearShare = (Real(1) - Real(fraction)) * Real(sample);
        if (rearShare != 0.0f) {
            push(2, rearShare, false);
            push(3, rearShare, true);
        }
    });
}
void SimpleDriveTorque::Entry(void* self, void* state) {
    static_cast<SimpleDriveTorque*>(self)->Distribute(*static_cast<ChassisState*>(state));
}
} // namespace nfs::car
NFS_BIND_CODE(0x0069fc00, nfs::car::SimpleDriveTorque::Entry);
#endif
