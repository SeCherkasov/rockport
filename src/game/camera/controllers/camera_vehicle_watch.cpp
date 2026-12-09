#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/camera/controllers/camera_vehicle_watch.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void NormalisePlanar(float* result, const float* source);
void CrossIntoFirst(float* result, const float* left, const float* right);
}

namespace nfs::camera {
namespace {
using RawWord = unsigned __attribute__((may_alias));
volatile RawWord& Word(float* result, unsigned index) {
    return reinterpret_cast<volatile RawWord*>(result)[index];
}
}

CameraVehicleWatch* CameraVehicleWatch::Initialize(CameraWatchSource* initialSource) {
    // Native captures the formal before the first receiver store.
    asm volatile("" : "+r" (initialSource) : : "memory");
    selectionTick = 0;
    source = initialSource;
    selectedVehicle = nullptr;
    hasVehicle = 0;
    selectionTick = 0;
    return this;
}

void CameraVehicleWatch::ResetReferences() {
    source = nullptr;
    selectedVehicle = nullptr;
}

void CameraVehicleWatch::SelectVehicle(void* vehicle) {
    selectedVehicle = vehicle;
    // Read after publishing the selection, including when the fields alias.
    selectionTick = *reinterpret_cast<const volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
}

void CameraVehicleWatch::ClearVehicle() {
    selectedVehicle = nullptr;
}

long double CameraVehicleWatch::CaptureUnit() {
    long double unit;
    const auto& value = *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
    // This load precedes identity publication in the native body. Extended
    // storage keeps the original loaded value without a new F32 rounding.
    asm volatile("flds %[value]\n\tfstpt %[unit]"
                 : [unit] "=m" (unit) : [value] "m" (value) : "st", "memory");
    return unit;
}

void CameraVehicleWatch::InitializeFrame(float* result) {
    constexpr unsigned cleared[] = {1u, 2u, 3u, 4u, 6u, 7u, 8u, 9u, 11u, 12u, 13u, 14u};
    for (unsigned index : cleared)
        Word(result, index) = 0;
    Word(result, 0) = 0x3f800000u;
    Word(result, 5) = 0x3f800000u;
    Word(result, 10) = 0x3f800000u;
    Word(result, 15) = 0x3f800000u;
}

void CameraVehicleWatch::SelectPlanarAxis(const CameraWatchSource* heldSource,
                                         float* result, const long double& unit) {
    const auto& tolerance = *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat0p001));
    // Keep 1-source[58] wide through FABS/FCOMP. TEST parity sends unordered
    // and greater to the raw-axis branch; only the alternate branch uses FCHS.
    asm volatile(
        "fldt %[unit]\n\tfsubs 0x58(%[source])\n\tfabs\n\t"
        "fcomps %[tolerance]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjp 1f\n\t"
        "flds 0x70(%[source])\n\tfchs\n\tfstps 0(%[result])\n\t"
        "flds 0x74(%[source])\n\tfchs\n\tfstps 4(%[result])\n\tjmp 2f\n\t"
        "1: movl 0x50(%[source]),%%eax\n\tmovl %%eax,0(%[result])\n\t"
        "movl 0x54(%[source]),%%eax\n\tmovl %%eax,4(%[result])\n\t2:"
        : : [unit] "m" (unit), [source] "r" (heldSource), [result] "r" (result),
            [tolerance] "m" (tolerance)
        : "eax", "st", "cc", "memory");
}

void CameraVehicleWatch::PublishPosition(const CameraWatchSource* heldSource, float* result) {
    // Both floating coordinates and raw X are captured before any output
    // store. This matters if a destination row aliases source coordinates.
    asm volatile(
        "flds 0x24(%[source])\n\tflds 0x28(%[source])\n\t"
        "movl 0x20(%[source]),%%eax\n\tfxch %%st(1)\n\t"
        "fstps 0x34(%[result])\n\tmovl %%eax,0x30(%[result])\n\t"
        "fstps 0x38(%[result])\n\tmovl $0x3f800000,0x3c(%[result])"
        : : [source] "r" (heldSource), [result] "r" (result)
        : "eax", "st", "st(1)", "memory");
}

void CameraVehicleWatch::ComposeFrame(float* result) const {
    const long double unit = CaptureUnit();
    InitializeFrame(result);
    // Identity stores can change the receiver's source cell. Capture it only
    // now, then retain that same source across both accepted math callbacks.
    CameraWatchSource* const heldSource = source;
    SelectPlanarAxis(heldSource, result, unit);
    math::NormalisePlanar(result, result);
    math::CrossIntoFirst(result + 4, result + 8, result);
    PublishPosition(heldSource, result);
}

CameraVehicleWatch* NFS_THISCALL InitializeCameraVehicleWatch(
    CameraVehicleWatch* owner, CameraWatchSource* source) {
    return owner->Initialize(source);
}
void NFS_THISCALL ResetCameraVehicleWatch(CameraVehicleWatch* owner) {
    owner->ResetReferences();
}
void NFS_THISCALL SelectCameraWatchedVehicle(CameraVehicleWatch* owner, void* vehicle) {
    owner->SelectVehicle(vehicle);
}
void NFS_THISCALL ClearCameraWatchedVehicle(CameraVehicleWatch* owner) {
    owner->ClearVehicle();
}
void NFS_THISCALL ComposeWatchedCameraFrame(const CameraVehicleWatch* owner, float* result) {
    owner->ComposeFrame(result);
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00469fe0, nfs::camera::InitializeCameraVehicleWatch);
NFS_DIAGNOSTIC_CODE(0x00469fe0, nfs::camera::InitializeCameraVehicleWatch);
NFS_BIND_CODE(0x0046a000, nfs::camera::ResetCameraVehicleWatch);
NFS_DIAGNOSTIC_CODE(0x0046a000, nfs::camera::ResetCameraVehicleWatch);
NFS_BIND_CODE(0x0046a010, nfs::camera::SelectCameraWatchedVehicle);
NFS_DIAGNOSTIC_CODE(0x0046a010, nfs::camera::SelectCameraWatchedVehicle);
NFS_BIND_CODE(0x0046a030, nfs::camera::ClearCameraWatchedVehicle);
NFS_DIAGNOSTIC_CODE(0x0046a030, nfs::camera::ClearCameraWatchedVehicle);
NFS_BIND_CODE(0x0046a040, nfs::camera::ComposeWatchedCameraFrame);
NFS_DIAGNOSTIC_CODE(0x0046a040, nfs::camera::ComposeWatchedCameraFrame);
