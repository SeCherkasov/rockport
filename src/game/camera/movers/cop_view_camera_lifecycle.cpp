#include "game/camera/views/copviewcameramover.h"
#include "game/camera/legacy/tcubic3d.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/camera/original_data/objects.h"

namespace nfs::math {
void NFS_THISCALL PublishViewportMetrics(void*, void*);
}
namespace nfs::camera {
void NFS_THISCALL Frames_475a50(void*, void*, void*, void*, void*);
namespace {
struct __attribute__((may_alias)) ConstructArguments {
    volatile unsigned recordIndex;
    void* const volatile actual80;
    void* const volatile actual84;
};
static_assert(sizeof(ConstructArguments) == 12);
struct Construction {
    CopViewCameraMover* self;
    void* const volatile* actual80;
    void* const volatile* actual84;
    volatile int baseCredit;
    unsigned recordIndex;
};
static_assert(offsetof(Construction, baseCredit) == 12);

// 47AD84..ADAC: both original formal reads precede PUSH size; state0
// begins while that word is pending, before the table/source publications.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* AllocateHead(Construction& state) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    void* result;
    asm volatile(
        "movl 4(%%edi),%%eax\n\tmovl (%%eax),%%ecx\n\t"
        "movl 8(%%edi),%%eax\n\tmovl (%%eax),%%edx\n\t"
        "pushl $44\n\tmovl $0,12(%%edi)\n\t"
        "movl $%c[table],(%%esi)\n\t"
        "movl %%ecx,128(%%esi)\n\tmovl %%edx,132(%%esi)\n\t"
        "call %c[allocate]\n\taddl $4,%%esp"
        : "=a"(result)
        : "S"(state.self), "D"(&state), [table] "i"(NFS_AT(rdata_00894D60, 0x48)),
          [allocate] "i"(static_cast<void*(*)(unsigned)>(&memory::runtime::Allocate))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

// Each allocation size is already pending when the preceding channel is
// published. The constructor result, including a substituted pointer, is kept.
template <unsigned Offset>
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* PublishAndAllocate(CopViewCameraMover* self, void* preceding) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    void* result;
    asm volatile("pushl $132\n\tmovl %%edi,%c[offset](%%esi)\n\t"
                 "call %c[allocate]\n\taddl $4,%%esp"
        : "=a"(result)
        : "S"(self), "D"(preceding), [offset] "i"(Offset),
          [allocate] "i"(static_cast<void*(*)(unsigned)>(&memory::runtime::Allocate))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseChannels(CopViewCameraMover* self) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    // 475A13: the first channel is captured and pushed BEFORE the table.
    // All three free arguments remain pending until the final ADD12.
    asm volatile("movl 136(%%esi),%%eax\n\tpushl %%eax\n\t"
        "movl $%c[table],(%%esi)\n\tcall %c[release]\n\t"
        "movl 140(%%esi),%%ecx\n\tpushl %%ecx\n\tcall %c[release]\n\t"
        "movl 144(%%esi),%%edx\n\tpushl %%edx\n\tcall %c[release]\n\t"
        "addl $12,%%esp"
        : : "S"(self), [table] "i"(NFS_AT(rdata_00894D60, 0x48)),
            [release] "i"(&memory::runtime::Release)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa)) CopViewCameraMover* ConstructIncoming(
    CopViewCameraMover* self, const ConstructArguments* incoming) {
    return self->Construct(incoming->recordIndex, incoming->actual80, incoming->actual84);
}
__attribute__((noipa)) CopViewCameraMover* DeleteIncoming(
    CopViewCameraMover* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0) memory::runtime::Release(self);
    return self;
}
}  // namespace

CopViewCameraMover* CopViewCameraMover::Construct(
    const volatile unsigned& actualRecord, void* const volatile& actual80,
    void* const volatile& actual84) {
    Construction state{this, &actual80, &actual84, -1, actualRecord};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &state);
    return this;
}
void CopViewCameraMover::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    CopViewCameraMover* const self = state.self;
    Construct_470890(self, state.recordIndex, 0x10u);
    auto* head = static_cast<CameraMotionCurve*>(AllocateHead(state));
    if (head != nullptr) {
        head->currentValueWord = 0;
        head->currentSlopeWord = 0;
        head->targetValueWord = 0;
        head->targetSlopeWord = 0;
        head->unknown20 = 0;
        head->valueWord = 0x3f333333u;
        head->phase = 0;
        head->tag = 1;
        head->ClearCoefficients();
    }
    auto* first = static_cast<CameraMotionCurves3*>(PublishAndAllocate<0x88>(self, head));
    if (first != nullptr) first = InitializeUniformCameraMotionCurves(first, 1u, 0x3f333333u);
    auto* second = static_cast<CameraMotionCurves3*>(PublishAndAllocate<0x8c>(self, first));
    if (second != nullptr) second = InitializeUniformCameraMotionCurves(second, 1u, 0x3f333333u);
    self->look = second;
    self->SeedChannels();
    state.baseCredit = -1;
}
void CopViewCameraMover::UnwindConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseCredit == 0) {
        state.baseCredit = -1;
        Destroy_470a10(state.self);
    }
}
void CopViewCameraMover::SeedChannels() {
    alignas(16) float eyeMatrix[16];
    alignas(16) float lookMatrix[16];
    Frames_475a50(this, nullptr, eyeMatrix, nullptr, lookMatrix);
    math::PublishViewportMetrics(this, lens);
    SeedEyeCubic_468c50(this, reinterpret_cast<tCubic3D*>(eye), eyeMatrix, nullptr);
    SeedLookCubic_468d30(this, reinterpret_cast<tCubic3D*>(look), lookMatrix, nullptr);
}
void CopViewCameraMover::Destroy() {
    ReleaseChannels(this);
    Destroy_470a10(this);
}
void NFS_THISCALL DestroyCopViewCameraMover(CopViewCameraMover* self) {
    self->Destroy();
}
CopViewCameraMover* NFS_THISCALL ConstructCopViewCameraMover(
    CopViewCameraMover*, unsigned, void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : [body] "i"(&ConstructIncoming) : "memory");
}
CopViewCameraMover* NFS_THISCALL DeleteCopViewCameraMover(CopViewCameraMover*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0047ad50, nfs::camera::ConstructCopViewCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047ad50, nfs::camera::ConstructCopViewCameraMover);
NFS_BIND_CODE(0x00475a10, nfs::camera::DestroyCopViewCameraMover);
NFS_DIAGNOSTIC_CODE(0x00475a10, nfs::camera::DestroyCopViewCameraMover);
NFS_BIND_CODE(0x0047aea0, nfs::camera::DeleteCopViewCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047aea0, nfs::camera::DeleteCopViewCameraMover);
