#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/init/game_flow_control.h"
#include "game/camera/views/copviewcameramover.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/math/vectors/vector_transform.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void NFS_THISCALL tCubic1D_Update(void*, float, float, float);
void NFS_THISCALL tCubic3D_Update(void*, float, float, float);
void NFS_THISCALL PublishFrameDeltas_4700d0(void*, const void*, float);
}
namespace nfs::camera {
void NFS_THISCALL Frames_475a50(void*, void*, void*, void*, void*);

struct alignas(16) CopViewCameraMover::FrameState {
    unsigned unknown00[4];
    float look[4];
    float eye[4];
    float up[4];
    float lookTransform[16];
    float eyeTransform[16];
    float frame[16];
};

void CopViewCameraMover::RestoreChannelValues() {
    lens->valueWord = 0x3f333333u;
    CameraMotionCurves3* const first = eye;
    first->axis[0].valueWord = 0x3f333333u;
    first->axis[1].valueWord = 0x3f333333u;
    first->axis[2].valueWord = 0x3f333333u;
    CameraMotionCurves3* const second = look;
    second->axis[0].valueWord = 0x3f333333u;
    second->axis[1].valueWord = 0x3f333333u;
    second->axis[2].valueWord = 0x3f333333u;
}
void CopViewCameraMover::PrepareFrames(FrameState& state) {
    static_assert(sizeof(FrameState) == 0x100);
    static_assert(offsetof(FrameState, look) == 0x10);
    static_assert(offsetof(FrameState, eye) == 0x20);
    static_assert(offsetof(FrameState, up) == 0x30);
    static_assert(offsetof(FrameState, lookTransform) == 0x40);
    static_assert(offsetof(FrameState, eyeTransform) == 0x80);
    static_assert(offsetof(FrameState, frame) == 0xc0);
    Frames_475a50(this, state.eyeTransform, nullptr, state.lookTransform, nullptr);
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CopViewCameraMover::StepChannels(void* heldStep) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    // The raw step is held across all callbacks. Each channel receiver is
    // freshly read before its three-word, callee-cleaned update packet.
    asm volatile(
        "movl 136(%%esi),%%ecx\n\tpushl $0\n\tpushl $0\n\tpushl %%edi\n\t"
        "call %c[scalar]\n\t"
        "movl 140(%%esi),%%ecx\n\tpushl $0\n\tpushl $0\n\tpushl %%edi\n\t"
        "call %c[vector]\n\t"
        "movl 144(%%esi),%%ecx\n\tpushl $0\n\tpushl $0\n\tpushl %%edi\n\t"
        "call %c[vector]"
        : : "S"(this), "D"(heldStep),
            [scalar] "i"(&math::tCubic1D_Update), [vector] "i"(&math::tCubic3D_Update)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CopViewCameraMover::BuildAndPublishFrame(void* heldStep, FrameState& state) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned skipLens;
    // 476369..6400: X travels as a raw word; Y/Z retain their FLD/FSTP32
    // conversions. The first transform word is pending before look-Y is
    // published, and both transform packets remain through BuildLookAt.
    asm volatile(
        "movl 140(%%esi),%%eax\n\t"
        "movl $0,48(%%edi)\n\tmovl $0,52(%%edi)\n\t"
        "movl $0x3f800000,56(%%edi)\n\t"
        "flds 88(%%eax)\n\tflds 44(%%eax)\n\tmovl (%%eax),%%eax\n\t"
        "fstps 36(%%edi)\n\tmovl %%eax,32(%%edi)\n\t"
        "movl 144(%%esi),%%eax\n\tfstps 40(%%edi)\n\t"
        "movl (%%eax),%%ecx\n\tflds 88(%%eax)\n\t"
        "leal 32(%%edi),%%edx\n\tflds 44(%%eax)\n\tpushl %%edx\n\t"
        "leal 128(%%edi),%%eax\n\tfstps 20(%%edi)\n\t"
        "movl %%ecx,16(%%edi)\n\tpushl %%eax\n\tfstps 24(%%edi)\n\t"
        "movl %%edx,%%ecx\n\tpushl %%ecx\n\tcall %c[transform]\n\t"
        "leal 16(%%edi),%%edx\n\tpushl %%edx\n\t"
        "leal 64(%%edi),%%eax\n\tpushl %%eax\n\t"
        "movl %%edx,%%ecx\n\tpushl %%ecx\n\tcall %c[transform]\n\t"
        "leal 48(%%edi),%%edx\n\tpushl %%edx\n\t"
        "leal 16(%%edi),%%eax\n\tpushl %%eax\n\t"
        "leal 32(%%edi),%%ecx\n\tpushl %%ecx\n\t"
        "leal 192(%%edi),%%edx\n\tpushl %%edx\n\tcall %c[lookAt]\n\t"
        "movl %c[skipLens],%%eax\n\taddl $40,%%esp"
        : "=a"(skipLens)
        : "S"(this), "D"(&state), [transform] "i"(&math::TransformVector3PhysicalReply),
          [lookAt] "i"(&math::BuildLookAtMatrix),
          [skipLens] "i"(&::nfs::copy::viewStatePublicationGate)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    if (skipLens == 0) {
        // The camera is fetched after the wide ST0 conversion callback;
        // only AX is published, exactly as the native lens channel.
        asm volatile("movl 136(%%esi),%%eax\n\tflds (%%eax)\n\t"
            "call %c[truncate]\n\tmovl 28(%%esi),%%ecx\n\t"
            "movw %%ax,196(%%ecx)"
            : : "S"(this), [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
              "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }
    asm volatile("movl 28(%%esi),%%ecx\n\tpushl %%ebx\n\t"
        "leal 192(%%edi),%%edx\n\tpushl %%edx\n\tcall %c[publish]"
        : : "S"(this), "D"(&state), "b"(heldStep),
            [publish] "i"(&math::PublishFrameDeltas_4700d0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void CopViewCameraMover::Update(void* const volatile& actualStep) {
    if (init::GameFlowControl::IsReady()) return;
    RestoreChannelValues();
    FrameState state;
    PrepareFrames(state);
    void* const step = actualStep;
    asm volatile("" : : "r"(step) : "memory");
    StepChannels(step);
    BuildAndPublishFrame(step, state);
}
namespace {
__attribute__((noipa)) void UpdateIncoming(CopViewCameraMover* self,
                                          void* const volatile* actualStep) {
    self->Update(*actualStep);
}
}  // namespace
void NFS_THISCALL UpdateCopViewCameraMover(CopViewCameraMover*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&UpdateIncoming) : "memory");
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x004762d0, nfs::camera::UpdateCopViewCameraMover);
NFS_DIAGNOSTIC_CODE(0x004762d0, nfs::camera::UpdateCopViewCameraMover);
