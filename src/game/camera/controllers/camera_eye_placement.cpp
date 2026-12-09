#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/camera/controllers/camera_eye_placement.h"
#include "game/render/scene/scene_view.h"
#include "game/camera/controllers/camera_aim_frame.h"
#include "game/world/legacy/planey.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "game/world/collision/wcollider.h"

// Existing provider contracts; their implementations stay outside this owner.
namespace nfs::camera { void* InvertRigidTransform_6bde60(void*, const void*); }
namespace nfs::math {
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
long double Distance3(const float*, const float*);
bool NFS_THISCALL SweepAside_470bf0(void*, int, const float*, const float*, float*);
void* eMulVector3(void*, const void*, const void*);
}
namespace nfs::world {
int AmIinATunnel(const void*, int);
void NFS_THISCALL PublishUprightNormal_402690(void*, float*);
}
namespace nfs::net {
bool NFS_THISCALL ProbeEither_789c90(void*, void*, void*, void*);
}

namespace nfs::camera {
namespace {
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
unsigned Raw(const float& value) {
    unsigned result;
    __builtin_memcpy(&result, &value, sizeof result);
    return result;
}
void StoreRaw(float& destination, unsigned value) {
    __builtin_memcpy(&destination, &value, sizeof value);
}
// FCOM, rather than a language comparison, retains invalid/unordered behavior.
unsigned short Compare(long double left, long double right) {
    unsigned short status;
    asm volatile("fldt %[right]\n\tfldt %[left]\n\tfcomp %%st(1)\n\t"
                 "fnstsw %%ax\n\tfstp %%st(0)"
        : "=a"(status) : [left] "m"(left), [right] "m"(right) : "st", "st(1)");
    return status;
}
bool Below(unsigned short status) { return (status & 0x0500u) == 0x0100u; }
bool Above(unsigned short status) { return (status & 0x4100u) == 0; }
void ToWorld(float* out, const float* point) {
    // Collision coordinates are (-Y,Z,X). Only Y crosses an x87 store.
    unsigned x, z;
    asm volatile("flds 4(%[point])\n\tmovl 8(%[point]),%[z]\n\t"
                 "fchs\n\tmovl 0(%[point]),%[x]\n\tfstps %[y]"
        : [x] "=&r"(x), [z] "=&r"(z), [y] "=m"(out[0])
        : [point] "r"(point) : "memory", "st");
    StoreRaw(out[1], z);
    StoreRaw(out[2], x);
}
}

CameraEyePlacement::CameraEyePlacement(CameraMover& mover, CameraEyeArguments& incoming)
    : mover_(mover), incoming_(incoming) {}

void CameraEyePlacement::SeedCandidate() {
    InvertRigidTransform_6bde60(inverse_, incoming_.transform);
    // Native47100A captures target only after the inverse callback. It is
    // held thereafter, while transform is reacquired before final projection.
    target_ = incoming_.target;
    asm volatile("" : "+r"(target_) : : "memory");
    for (unsigned axis = 0; axis != 3; ++axis)
        candidate_[axis] = Narrow(static_cast<long double>(Eye()[axis]) *
                                 Constant(NFS_AT(cameraCurveHalfRecord)));
    math::MultiplyAdd3IntoFirst(candidate_, candidate_, target_, 0.5f);
    for (float& axis : displacement_) StoreRaw(axis, 0);
    const long double radius =
        (math::Distance3(target_, Eye()) + Constant(NFS_AT(sharedUnitAndBaseInterface))) *
        Constant(NFS_AT(cameraCurveHalfRecord));
    normalOrOffset_[0] = Narrow(radius);
    if (Above(Compare(radius, Constant(NFS_AT(rdata_00894C1C)))))
        StoreRaw(normalOrOffset_[0], 0x41c73333u);
}

void CameraEyePlacement::RefreshCollider() {
    float centre[3];
    ToWorld(centre, candidate_);
    // The radius is a raw DWORD; no extra floating-point argument transport.
    world::WCollider::Refresh(mover_.collider,
        reinterpret_cast<const unsigned*>(centre), Raw(normalOrOffset_[0]), 1);
}

void CameraEyePlacement::DisplaceEye() {
    ToWorld(worldPoint_, Eye());
    displaced_ = math::SweepAside_470bf0(&mover_,
        reinterpret_cast<int>(mover_.collider), target_, Eye(), displacement_);
    Eye()[0] = Narrow(static_cast<long double>(Eye()[0]) + displacement_[0]);
    const render::SceneView* const subject = render::SceneViewRegistry::Get(mover_.recordIndex);
    Eye()[1] = Narrow(static_cast<long double>(Eye()[1]) + displacement_[1]);
    Eye()[2] = Narrow(static_cast<long double>(Eye()[2]) + displacement_[2]);
    inTunnel_ = world::AmIinATunnel(subject, 1) != 0;
    ToWorld(worldPoint_, Eye());
    if (!inTunnel_) {
        const long double floor = static_cast<long double>(target_[2]) +
                                  Constant(NFS_AT(cameraCurveHalfRecord));
        if (Below(Compare(Eye()[2], floor))) worldPoint_[1] = Narrow(floor);
    }
}

void CameraEyePlacement::ConstrainHeight() {
    world::Construct_449320(&surface_, 0x3ccccccdu);
    net::ProbeEither_789c90(&surface_, mover_.collider, worldPoint_,
                            reinterpret_cast<void*>(1u));
    const auto* const found = reinterpret_cast<const volatile unsigned char*>(&surface_) + 0x30;
    if ((*found & 1u) == 0) return;
    // This reuses radius storage for the complete three-word upright normal.
    world::PublishUprightNormal_402690(&surface_, normalOrOffset_);
    const long double height = sweep04::WWorldMath_GetPlaneY(
        normalOrOffset_, &surface_, worldPoint_);
    const long double lower = height + Constant(NFS_AT(sharedFloatQuarter));
    if (Below(Compare(Eye()[2], lower))) Eye()[2] = Narrow(lower);
    if (inTunnel_) {
        // Upper bound uses the original wide height, not the rounded lower.
        const long double upper = height + Constant(NFS_AT(rdata_00894C18));
        if (Above(Compare(Eye()[2], upper))) Eye()[2] = Narrow(upper);
    }
}

bool CameraEyePlacement::ProjectAndReaim() {
    transform_ = incoming_.transform;
    math::eMulVector3(localTarget_, transform_, target_);
    const unsigned short status = Compare(localTarget_[2], Constant(NFS_AT(sharedFloatZero)));
    // TEST AH,41 / JP accepts positive and unordered; zero and negative fail.
    if ((status & 0x4100u) != 0 && (status & 0x4100u) != 0x4100u) return false;
    const auto& one = Constant(NFS_AT(sharedUnitAndBaseInterface));
    asm volatile("flds %[one]\n\tfdivs %[z]\n\tflds %[x]\n\t"
                 "fmul %%st(1),%%st\n\tfstps %[outX]\n\t"
                 "fmuls %[y]\n\tfstps %[outY]"
        : [outX] "=m"(normalOrOffset_[0]), [outY] "=m"(normalOrOffset_[1])
        : [one] "m"(one), [x] "m"(localTarget_[0]), [y] "m"(localTarget_[1]),
          [z] "m"(localTarget_[2]) : "memory", "st", "st(1)");
    ReaimCameraTransform(&mover_, transform_, Eye(), target_, normalOrOffset_);
    return true;
}

unsigned char CameraEyePlacement::Place() {
    SeedCandidate();
    RefreshCollider();
    DisplaceEye();
    ConstrainHeight();
    return ProjectAndReaim() ? displaced_ : 0;
}

__attribute__((noipa)) static unsigned char PlaceIncoming(CameraMover* mover,
                                                          CameraEyeArguments* incoming) {
    CameraEyePlacement placement(*mover, *incoming);
    return placement.Place();
}

__attribute__((naked, noipa)) unsigned char NFS_THISCALL PlaceCameraEye(
    CameraMover*, float*, const float*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %c[run]\n\taddl $8,%%esp\n\tleave\n\t"
                 ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $8"
        : : [run] "i"(&PlaceIncoming) : "memory");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00470fe0, nfs::camera::PlaceCameraEye);
NFS_DIAGNOSTIC_CODE(0x00470fe0, nfs::camera::PlaceCameraEye);
