#include "game/car/powertrain/engineracer.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) RuntimeResetWord {
    volatile unsigned bits;
};

void ClearBits(volatile float& value) {
    reinterpret_cast<volatile RuntimeResetWord*>(&value)->bits = 0u;
}

unsigned ReadBits(const volatile float& value) {
    return reinterpret_cast<const volatile RuntimeResetWord*>(&value)->bits;
}
}  // namespace

int EngineRacer::ResetRuntimeState() {
    EngineRpmLimits* const heldLimits = rpmLimits;
    ClearBits(driveTorque);
    volatile long double scaledMinimum =
        static_cast<long double>(heldLimits->minimum) *
        *OpaqueAt<const volatile float>(NFS_AT(rdata_008A9398));
    ClearBits(angularAcceleration);
    angularVelocity = static_cast<float>(scaledMinimum);
    // Native holds the limits pointer, but reads minimum again after the F32
    // publication, now as raw bits rather than reusing the earlier float.
    displayRpmBits = ReadBits(heldLimits->minimum);

    ClearBits(wheelAngularVelocity);
    simulationClutch.mode = 0u;
    simulationClutch.remainingTime.bits = 0u;
    ClearBits(shiftTimer);
    unk_90Word = 0u;
    unk_94Word = 0u;
    ClearBits(boostFraction);
    pendingRatio = 0u;
    shiftState = 0u;
    selectedGear = 2;
    unk_100 = 0u;
    ClearBits(slipError);
    ClearBits(throttle);
    nitrousFactor = 1.0f;
    sportShiftHoldBits = 0u;

    // RefreshRatings has a void owner declaration. Keep the existing native
    // int boundary until the EAX residue forwarded by this entry is proven.
    return CodeAt<int NFS_THISCALL(void*)>(0x00691ed0u)(this);
}

__attribute__((force_align_arg_pointer))
int NFS_THISCALL EngineRacer::ResetRuntimeStateEntry(void* self) {
    return static_cast<EngineRacer*>(self)->ResetRuntimeState();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a0760, nfs::car::EngineRacer::ResetRuntimeStateEntry);
NFS_DIAGNOSTIC_CODE(0x006a0760, nfs::car::EngineRacer::ResetRuntimeStateEntry);
