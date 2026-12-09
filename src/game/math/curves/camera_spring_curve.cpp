#include "game/math/curves/camera_spring_curve.h"
#include "game/math/calculation.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include <bit>
#include <cstring>

namespace nfs::math {
namespace {
template<class T> T Read(const void* p, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset, sizeof value);
    return value;
}
template<class T> void Write(void* p, unsigned offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof value);
}
constexpr float Epsilon = std::bit_cast<float>(0x358637bdu);
}
void StepCameraSpring(void* self) {
    const short phase = Read<short>(self, 0x28);
    if (phase != 1 && phase != 2) return;
    if (phase == 2) {
        Write(self, 0x20, 0u);
        Write(self, 4, 0u);
        Write(self, 0x28, short(1));
    }
    WithPrecision([&]<class Real>() {
        const Real pull = (Real(Read<float>(self, 8)) - Read<float>(self, 0)) * Read<float>(self, 0x24);
        const Real speed = (pull - Real(Read<float>(self, 4)) * Real(0.5)) + Read<float>(self, 4);
        Write(self, 4, static_cast<float>(speed));
        const Real value = speed + Read<float>(self, 0);
        Write(self, 0, static_cast<float>(value));
        Real remaining = Real(Read<float>(self, 8)) - value;
        if (remaining < 0) remaining = -remaining;
        if (remaining < Epsilon) Write(self, 0x28, short(0));
    });
}
void StepCameraCurve(void* self, float step, float speedLimit, float accelerationLimit) {
    const short phase = Read<short>(self, 0x28);
    if (phase != 1 && phase != 2) return;
    WithPrecision([&]<class Real>() {
        if (phase == 2) {
            Write(self, 0x20, 0u);
            if (Read<short>(self, 0x2a) == 0) Write(self, 0x28, short(1));
            if (speedLimit > 0) PublishSlopeIfSteepBody(self, speedLimit);
            const Real span = Real(Read<float>(self, 8)) - Read<float>(self, 0);
            const Real rates = Real(Read<float>(self, 12)) + Read<float>(self, 4);
            Write(self, 0x1c, Read<unsigned>(self, 0));
            Write(self, 0x18, Read<unsigned>(self, 4));
            Write(self, 0x10, static_cast<float>(rates - (span + span)));
            Write(self, 0x14, static_cast<float>((span * Real(3) - Read<float>(self, 12)) - (Real(Read<float>(self, 4)) + Read<float>(self, 4))));
            if (accelerationLimit > 0) ClampCurveEndsBody(self, accelerationLimit);
        }
        if (Read<float>(self, 0x24) > Epsilon)
            Write(self, 0x20, static_cast<float>(Real(step) / Read<float>(self, 0x24) + Read<float>(self, 0x20)));
        else Write(self, 0x20, 0x3f800000u);
        if (Read<float>(self, 0x20) > 1) {
            Write(self, 0x20, 0x3f800000u);
            Write(self, 0, Read<unsigned>(self, 8));
            Write(self, 4, Read<unsigned>(self, 12));
            Write(self, 0x28, short(0));
        }
        const Real fraction = Read<float>(self, 0x20);
        const Real cubic = fraction * Read<float>(self, 0x10);
        Write(self, 0, static_cast<float>(((cubic + Read<float>(self, 0x14)) * fraction + Read<float>(self, 0x18)) * fraction + Read<float>(self, 0x1c)));
        Write(self, 4, static_cast<float>((cubic * Real(3) + (Real(Read<float>(self, 0x14)) + Read<float>(self, 0x14))) * fraction + Read<float>(self, 0x18)));
    });
}
#if defined(__x86_64__)
void StepSpring(void* self) { StepCameraSpring(self); }
void NFS_THISCALL StepCurve_46bdc0(void* self, float step, float speed, float acceleration) {
    StepCameraCurve(self, step, speed, acceleration);
}
#endif
}
