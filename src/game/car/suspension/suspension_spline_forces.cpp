#include "game/car/suspension/suspension_spline_forces_internal.h"

namespace nfs::car {
using namespace spline_forces;
void SuspensionSpline::SolveWheelForces(ChassisState& state) {
    SuspensionForceContext context{state};
    PrepareWheelForces(context);
    for (unsigned i = 0; i < 4; ++i) SolveWheelContact(context, i);
    ResolveWheelForces(context);
}

void SuspensionSpline::ResolveWheelForces(SuspensionForceContext& context) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = View(*this);
    auto& resolved = context.resolved;
    auto& forceSum = context.forceSum;
    auto& torqueSum = context.torqueSum;
    auto& maxDelta = context.maxDelta;
    auto& onGround = context.onGround;
    // 0x006AF311..0x006AF3B6: through local space, keeping the force's y
    // and the torque's x and z, then Resolve.
    if (resolved) {
#if defined(__i386__)
        void* body = storage.body;
        TableOf<BodyTable>(body).worldToLocal(body, torqueSum, 0);
        body = storage.body;
        TableOf<BodyTable>(body).worldToLocal(body, forceSum, 0);
        body = storage.body;
        torqueSum[1] = 0.0f;
        forceSum[0] = 0.0f;
        forceSum[2] = 0.0f;
        TableOf<BodyTable>(body).localToWorld(body, torqueSum, 0);
        body = storage.body;
        TableOf<BodyTable>(body).localToWorld(body, forceSum, 0);
        body = storage.body;
        TableOf<BodyTable>(body).resolve(body, forceSum, torqueSum);
#else
        storage.runtime->ToLocal(torqueSum);storage.runtime->ToLocal(forceSum);
        torqueSum[1]=0;forceSum[0]=0;forceSum[2]=0;
        storage.runtime->ToWorld(torqueSum);storage.runtime->ToWorld(forceSum);
        storage.runtime->Resolve(forceSum,torqueSum);
#endif
    }

    // 0x006AF3BC..0x006AF40F: lift the wheels and the body by the overshoot.
    if (maxDelta > Zero()) {

        unsigned count = wheel_forces::ForceWheelCount(storage);
        for (unsigned i = 0; count != 0 && i < count;) {
            Wheel* const wheel = storage.wheels[i];
            wheel->worldPosition.value[1] =
                Narrow(Wide(maxDelta) + wheel->worldPosition.value[1]);
            ++i;
            count = wheel_forces::ForceWheelCount(storage);
        }
        wheel_forces::ForceLift(storage,maxDelta);
    }
    storage.loadedWheels = onGround;
    });
}

void NFS_THISCALL SuspensionSpline::SolveWheelForcesEntry(void* self, void* state) {
    static_cast<SuspensionSpline*>(self)->SolveWheelForces(*static_cast<ChassisState*>(state));
}
} // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x006AE710, nfs::car::SuspensionSpline::SolveWheelForcesEntry);
NFS_DIAGNOSTIC_CODE(0x006AE710, nfs::car::SuspensionSpline::SolveWheelForcesEntry);

#endif
