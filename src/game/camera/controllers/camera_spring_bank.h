#pragma once

#include "game/camera/controllers/camera_motion_curves.h"

namespace nfs::camera {

struct CameraSpringBank;
using CameraSpringHook = unsigned(CameraSpringBank*, unsigned);
#if defined(__x86_64__)
struct CameraSpringTable {
    void (*advance)(CameraSpringBank*, unsigned);
    unsigned (*dispatch)(CameraSpringBank*, unsigned);
};
#endif

// Observed 0x170-byte prefix at native table 0x894B4C. The eight existing
// motion records share their accepted 0x2c layout; the bank supplies setup,
// coordinated stepping, and the optional completion hook.
struct __attribute__((may_alias)) CameraSpringBank {
#if defined(__i386__)
    unsigned volatile table;
#else
    const CameraSpringTable* volatile table;
#endif
    CameraMotionCurves3 first;
    CameraMotionCurves3 second;
    CameraMotionCurve firstScalar;
    CameraMotionCurve secondScalar;
    unsigned volatile scaleWord;
    unsigned volatile unknown168;
    CameraSpringHook* volatile hook;

    CameraSpringBank* Initialize();
    void RestoreTable();
#if defined(__i386__)
    CameraSpringBank* Dispose(unsigned heldFlags);
#endif
    void Advance(unsigned heldSecondWord);
    unsigned Dispatch(const volatile unsigned& actualValue);

private:
    void SeedScalarValues();
    void ClearScalarSlopes();
    void CompleteInitialValues();
};
#if defined(__i386__)
static_assert(sizeof(CameraSpringBank) == 0x170);
static_assert(offsetof(CameraSpringBank, first) == 4);
static_assert(offsetof(CameraSpringBank, second) == 0x88);
static_assert(offsetof(CameraSpringBank, firstScalar) == 0x10c);
static_assert(offsetof(CameraSpringBank, secondScalar) == 0x138);
static_assert(offsetof(CameraSpringBank, scaleWord) == 0x164);
static_assert(offsetof(CameraSpringBank, hook) == 0x16c);
#endif

CameraSpringBank* NFS_THISCALL ConstructCameraSpringBank(CameraSpringBank*);
void NFS_THISCALL RestoreCameraSpringBankTable(CameraSpringBank*);
#if defined(__i386__)
CameraSpringBank* NFS_THISCALL DeleteCameraSpringBank(CameraSpringBank*, unsigned);
#endif
void AdvanceCameraSpringBank(CameraSpringBank*, unsigned heldSecondWord);
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
unsigned NFS_THISCALL DispatchCameraSpringHook(CameraSpringBank*, unsigned value);

}  // namespace nfs::camera
