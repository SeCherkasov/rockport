#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/memory/runtime_memory.h"
#include "game/camera/movers/look_at_camera_mover.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/math/matrices/matrix.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
void* NFS_THISCALL Construct_470890(void*, unsigned recordIndex, unsigned kind);
void NFS_THISCALL Destroy_470a10(void*);

struct LookAtCameraMover::Pose {
    float eye[4], aim[4], up[4];
    unsigned short lens;
};

LookAtCameraMover* LookAtCameraMover::Construct(unsigned recordIndex) {
    Construct_470890(this, recordIndex, 0xa);
    table = NFS_AT(rdata_00894EE0, 0x48);
    eye.x = 0x3f800000u;
    eye.y = 0x3f800000u;
    eye.z = 0x3f800000u;
    aim.x = 0;
    aim.y = 0;
    aim.z = 0;
    up.x = 0;
    up.y = 0;
    up.z = 0x3f800000u;
    lens = 0x1770;
    return this;
}

void LookAtCameraMover::Destroy() {
    table = NFS_AT(rdata_00894EE0, 0x48);
    Destroy_470a10(this);
}

LookAtCameraMover* LookAtCameraMover::DeleteArgument(LookAtCameraMover* self,
    const volatile unsigned& actualFlags) {
    self->Destroy();
    if ((actualFlags & 1) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

void LookAtCameraMover::CapturePose(Pose& pose) const {
    // Preserve native coordinate-read order and the held lens before the
    // matrix callback. Fourth vector words remain untouched.
    const unsigned eyeX = eye.x;
    const unsigned eyeY = eye.y;
    const unsigned eyeZ = eye.z;
    StoreWord(pose.eye, 0, eyeX);
    const unsigned aimX = aim.x;
    StoreWord(pose.eye, 4, eyeY);
    const unsigned aimY = aim.y;
    StoreWord(pose.aim, 0, aimX);
    const unsigned upX = up.x;
    StoreWord(pose.eye, 8, eyeZ);
    const unsigned aimZ = aim.z;
    pose.lens = lens;
    StoreWord(pose.aim, 4, aimY);
    const unsigned upY = up.y;
    StoreWord(pose.up, 0, upX);
    StoreWord(pose.aim, 8, aimZ);
    const unsigned upZ = up.z;
    StoreWord(pose.up, 4, upY);
    StoreWord(pose.up, 8, upZ);
}

// EBP remains the CFA base while the final native thiscall packet is pending.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void LookAtCameraMover::UpdateArgument(const volatile unsigned& actualStep) {
    Pose pose;
    float frame[16];
    CapturePose(pose);
    math::BuildLookAtMatrix(frame, pose.eye, pose.aim, pose.up);
    if (*reinterpret_cast<const volatile int*>(NFS_AT(viewStatePublicationGate)) == 0) {
        *reinterpret_cast<volatile unsigned short*>(
            static_cast<unsigned char*>(renderer) + 0xc4) = pose.lens;
    }

    // 47765D..477669: read the true incoming word only after the callback,
    // then reload the renderer. No float load/store may alter these bits.
    asm volatile("movl %[step], %%edx\n\t"
        "movl 0x1c(%%esi), %%ecx\n\t"
        "pushl %%edx\n\t"
        "pushl %%edi\n\t"
        "call %P[publish]"
        :
        : "S"(this), "D"(frame), [step] "m"(actualStep),
          [publish] "i"(&::nfs::math::PublishFrameDeltas_4700d0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void* NFS_THISCALL Construct_477540(void* self, unsigned recordIndex) {
    return static_cast<LookAtCameraMover*>(self)->Construct(recordIndex);
}
void NFS_THISCALL DestroyLookAtCameraMover(void* self) {
    static_cast<LookAtCameraMover*>(self)->Destroy();
}
void __attribute__((noipa)) NFS_THISCALL BuildAndSubmit_4775c0(void* self,
    float step) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(step) : "memory");
    static_cast<LookAtCameraMover*>(self)->UpdateArgument(*incoming);
}
void* __attribute__((noipa)) NFS_THISCALL DeleteLookAtCameraMover(void* self,
    unsigned flags) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(flags) : "memory");
    return LookAtCameraMover::DeleteArgument(
        static_cast<LookAtCameraMover*>(self), *incoming);
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x00477540, nfs::camera::Construct_477540);
NFS_DIAGNOSTIC_CODE(0x00477540, nfs::camera::Construct_477540);
NFS_BIND_CODE(0x004775b0, nfs::camera::DestroyLookAtCameraMover);
NFS_DIAGNOSTIC_CODE(0x004775b0, nfs::camera::DestroyLookAtCameraMover);
NFS_BIND_CODE(0x004775c0, nfs::camera::BuildAndSubmit_4775c0);
NFS_DIAGNOSTIC_CODE(0x004775c0, nfs::camera::BuildAndSubmit_4775c0);
NFS_BIND_CODE(0x0047afd0, nfs::camera::DeleteLookAtCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047afd0, nfs::camera::DeleteLookAtCameraMover);
