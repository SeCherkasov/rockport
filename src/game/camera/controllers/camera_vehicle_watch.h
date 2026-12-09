#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::camera {
// Source fields read by the watch's frame builder. Their producer is external.
struct __attribute__((may_alias)) CameraWatchSource {
    unsigned char unk_00[0x20];
    volatile unsigned position[3];
    unsigned char unk_2c[0x24];
    volatile unsigned planarAxis[2];
    volatile float unk_58;
    unsigned char unk_5c[0x14];
    volatile float alternateAxis[2];
};
static_assert(offsetof(CameraWatchSource, planarAxis) == 0x50);
static_assert(offsetof(CameraWatchSource, alternateAxis) == 0x70);

// A non-owning camera source and the vehicle most recently selected in its view.
struct __attribute__((may_alias)) CameraVehicleWatch {
    CameraWatchSource* volatile source;
    void* volatile selectedVehicle;
    volatile unsigned selectionTick;
    volatile unsigned char hasVehicle;
    unsigned char unk_0d[3];

    CameraVehicleWatch* Initialize(CameraWatchSource* initialSource);
    void ResetReferences();
    void SelectVehicle(void* vehicle);
    void ClearVehicle();
    void ComposeFrame(float* result) const;
private:
    static long double CaptureUnit();
    static void InitializeFrame(float* result);
    static void SelectPlanarAxis(const CameraWatchSource* source, float* result,
                                 const long double& unit);
    static void PublishPosition(const CameraWatchSource* source, float* result);
};
static_assert(offsetof(CameraVehicleWatch, selectedVehicle) == 4);
static_assert(offsetof(CameraVehicleWatch, selectionTick) == 8);
static_assert(offsetof(CameraVehicleWatch, hasVehicle) == 0xc);
static_assert(sizeof(CameraVehicleWatch) == 0x10);

CameraVehicleWatch* NFS_THISCALL InitializeCameraVehicleWatch(
    CameraVehicleWatch*, CameraWatchSource*);
void NFS_THISCALL ResetCameraVehicleWatch(CameraVehicleWatch*);
void NFS_THISCALL SelectCameraWatchedVehicle(CameraVehicleWatch*, void*);
void NFS_THISCALL ClearCameraWatchedVehicle(CameraVehicleWatch*);
void NFS_THISCALL ComposeWatchedCameraFrame(const CameraVehicleWatch*, float*);
} // namespace nfs::camera
