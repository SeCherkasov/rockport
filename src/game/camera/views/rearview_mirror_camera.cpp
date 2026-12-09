#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/camera/motion/camera_impact_shake.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/camera/views/rearviewmirrorcameramover.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
void* NFS_THISCALL Construct_470890(void*, unsigned, unsigned);
void NFS_THISCALL Destroy_470a10(void*);
}
namespace nfs::math {
void* eRotateX(void*, const void*, unsigned);
void* eRotateY(void*, const void*, unsigned);
void* eRotateZ(void*, const void*, unsigned);
void NFS_THISCALL PublishFrameDeltas_4700d0(void*, const void*, float);
}
namespace nfs::world {
void* eMulMatrix(void*, const void*, const void*);
}
namespace nfs::sweep06 {
void* Relay_45ed30(void*, const void*);
}

namespace nfs::camera {
namespace {
struct __attribute__((may_alias)) MirrorAvailability {
    unsigned char unk_00[0x39];
    unsigned char enabled;
};
struct __attribute__((may_alias)) MirrorPlayer {
    unsigned char unk_00[0x10];
    MirrorAvailability* availability;
};
static_assert(offsetof(MirrorAvailability, enabled) == 0x39);
static_assert(offsetof(MirrorPlayer, availability) == 0x10);
volatile RearViewMirrorCameraMover* Fields(RearViewMirrorCameraMover* self) {
    return self;
}
bool IsCameraLocked() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(viewStatePublicationGate)) != 0;
}

// FLD/FCHS/FSTP retains x87 handling of signed zero and signalling NaNs.
// The pose words are sampled in X/Y/Z order, each rounded before the next.
void PlaceInversePosition(math::Matrix4& frame, const MirrorCameraAnchor* anchor) {
    asm volatile(
        "flds 0x20(%1)\n\tfchs\n\tfstps 0x30(%0)\n\t"
        "flds 0x24(%1)\n\tfchs\n\tfstps 0x34(%0)\n\t"
        "flds 0x28(%1)\n\tfchs\n\tfstps 0x38(%0)"
        :: "r"(&frame), "r"(anchor) : "memory", "st");
}

// 4767D1..476817: the lock word is captured after X's FADD, before its
// FSTP and before Y/Z are read. The additions are constant-first, with one
// single-precision rounding per component. No callback crosses this kernel.
bool OffsetMirrorFrame(math::Matrix4& frame) {
    unsigned locked;
    asm volatile(
        "flds " NFS_ASM_AT(data_008EE2B0, +0x0, 0x008ee2b0) "\n\tfadds 0x30(%1)\n\t"
        "movl " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) ",%0\n\tfstps 0x30(%1)\n\t"
        "flds " NFS_ASM_AT(data_008EE2B4, +0x0, 0x008ee2b4) "\n\tfadds 0x34(%1)\n\tfstps 0x34(%1)\n\t"
        "flds " NFS_ASM_AT(data_008EE2B8, +0x0, 0x008ee2b8) "\n\tfadds 0x38(%1)\n\tfstps 0x38(%1)"
        : "=&r"(locked) : "r"(&frame) : "memory", "st");
    return locked != 0;
}
}  // namespace

RearViewMirrorCameraMover* RearViewMirrorCameraMover::Construct(
    RearViewMirrorCameraMover* self, unsigned recordIndex,
    const volatile unsigned& anchorWord) {
    Construct_470890(self, recordIndex, 5);
    // The owner word belongs to the true incoming constructor slot. The base
    // constructor may publish to it, so sample it only after that call.
    auto* const anchor = reinterpret_cast<MirrorCameraAnchor*>(anchorWord);
    Fields(self)->table = ::nfs::camera::interface_tables::kRearviewMirror.Address();
    Fields(self)->anchor = anchor;
    if (!IsCameraLocked()) {
        Fields(self)->rig->mirrorState = 0;
    }
    return self;
}

void RearViewMirrorCameraMover::Destroy() {
    Fields(this)->table = ::nfs::camera::interface_tables::kRearviewMirror.Address();
    Destroy_470a10(this);
}

RearViewMirrorCameraMover* RearViewMirrorCameraMover::Delete(
    const volatile unsigned& flagsWord) {
    Destroy();
    // Native deleting destructor tests its caller's slot after destruction.
    if ((flagsWord & 1) != 0) memory::runtime::Release(this);
    return this;
}

MirrorCameraAnchor* RearViewMirrorCameraMover::Anchor() const {
    return static_cast<const volatile RearViewMirrorCameraMover*>(this)->anchor;
}

void RearViewMirrorCameraMover::UpdateFrameArguments(
    const volatile unsigned& stepWord) {
    auto* const player = *reinterpret_cast<MirrorPlayer* const volatile*>(
        NFS_AT(bss_0091CF90));
    if (static_cast<const volatile MirrorAvailability*>(
            static_cast<const volatile MirrorPlayer*>(player)->availability)->enabled == 0) {
        return;
    }

    MirrorCameraAnchor* const pose = Fields(this)->anchor;
    alignas(16) math::Matrix4 translation;
    // Native identity stores precede the three sampled position words.
    translation.rows[3][0] = 0;
    translation.rows[3][1] = 0;
    translation.rows[3][2] = 0;
    translation.rows[0][0] = 1;
    translation.rows[0][1] = 0;
    translation.rows[0][2] = 0;
    translation.rows[0][3] = 0;
    translation.rows[1][0] = 0;
    translation.rows[1][1] = 1;
    translation.rows[1][2] = 0;
    translation.rows[1][3] = 0;
    translation.rows[2][0] = 0;
    translation.rows[2][1] = 0;
    translation.rows[2][2] = 1;
    translation.rows[2][3] = 0;
    translation.rows[3][3] = 1;
    PlaceInversePosition(translation, pose);

    alignas(16) math::Matrix4 source, rotation, frame;
    math::CopyMatrix4x4_444fe0(&source, &pose->orientation);
    sweep06::Relay_45ed30(&rotation, &source);
    math::eRotateX(&rotation, &rotation, 0x4000);
    math::eRotateY(&rotation, &rotation, 0x4000);
    math::eRotateZ(&rotation, &rotation, 0);
    world::eMulMatrix(&frame, &translation, &rotation);

    if (!OffsetMirrorFrame(frame)) {
        Fields(this)->rig->fieldOfView = 0x4e20;
    }
    // Reload the rig for each native publication; keep the global words raw.
    Fields(this)->rig->nearPlane = *reinterpret_cast<const volatile unsigned*>(
        NFS_AT(data_008EDED8));
    Fields(this)->rig->farPlane = *reinterpret_cast<const volatile unsigned*>(
        NFS_AT(data_008EDEDC));
    ApplyCameraImpactShake(Fields(this)->shakeKind, &frame);
    const unsigned step = stepWord;
    math::PublishFrameDeltas_4700d0(
        Fields(this)->rig, &frame, __builtin_bit_cast(float, step));
}

// Address entries preserve the original incoming cells. In particular neither
// the constructor's anchor nor the frame's delta is an entry-time snapshot.
RearViewMirrorCameraMover* NFS_THISCALL ConstructRearViewMirror(
    RearViewMirrorCameraMover* self, unsigned recordIndex, unsigned anchorWord) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(anchorWord) : "memory");
    return RearViewMirrorCameraMover::Construct(self, recordIndex, *incoming);
}
void NFS_THISCALL DestroyRearViewMirror(RearViewMirrorCameraMover* self) {
    self->Destroy();
}
RearViewMirrorCameraMover* NFS_THISCALL DeleteRearViewMirror(
    RearViewMirrorCameraMover* self, unsigned flagsWord) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(flagsWord) : "memory");
    return self->Delete(*incoming);
}
MirrorCameraAnchor* NFS_THISCALL RearViewMirrorAnchor(
    const RearViewMirrorCameraMover* self) {
    return self->Anchor();
}
void NFS_THISCALL UpdateRearViewMirror(
    RearViewMirrorCameraMover* self, unsigned stepWord) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(stepWord) : "memory");
    self->UpdateFrameArguments(*incoming);
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x00476630, nfs::camera::ConstructRearViewMirror);
NFS_DIAGNOSTIC_CODE(0x00476630, nfs::camera::ConstructRearViewMirror);
NFS_BIND_CODE(0x00476670, nfs::camera::RearViewMirrorAnchor);
NFS_DIAGNOSTIC_CODE(0x00476670, nfs::camera::RearViewMirrorAnchor);
NFS_BIND_CODE(0x00476680, nfs::camera::DestroyRearViewMirror);
NFS_DIAGNOSTIC_CODE(0x00476680, nfs::camera::DestroyRearViewMirror);
NFS_BIND_CODE(0x00476690, nfs::camera::UpdateRearViewMirror);
NFS_DIAGNOSTIC_CODE(0x00476690, nfs::camera::UpdateRearViewMirror);
NFS_BIND_CODE(0x0047aee0, nfs::camera::DeleteRearViewMirror);
NFS_DIAGNOSTIC_CODE(0x0047aee0, nfs::camera::DeleteRearViewMirror);
