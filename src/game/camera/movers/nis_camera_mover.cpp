#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/memory/runtime_memory.h"
#include "game/camera/controllers/camera_motion_curves.h"
#include "game/camera/controllers/camera_overlay.h"
#include "game/camera/controllers/cameramover.h"
#include "game/camera/movers/nis_camera_mover.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
struct __attribute__((may_alias)) NISScalarChannel {
    unsigned volatile coefficients[8];
    unsigned volatile unk_20;
    unsigned volatile scale;
    unsigned short volatile unk_28, unk_2a;
};
static_assert(sizeof(NISScalarChannel) == 0x2c);
namespace {
using Plain = void NFS_THISCALL(void*);
using RawWord = unsigned __attribute__((may_alias));
volatile RawWord& Raw(void* object, unsigned offset) {
    return *reinterpret_cast<volatile RawWord*>(reinterpret_cast<unsigned>(object) + offset);
}
struct Construction {
    NISCameraMover* self;
    void* owner;
    const volatile unsigned* frameCell;
    volatile int credit;
};
struct Destruction { NISCameraMover* self; volatile int credit; };

// 0x48479E: the 84h word is outgoing before credit 0 and the clock store.
__attribute__((naked,noipa)) void* NFS_STDCALL BeginChannels(
    [[maybe_unused]] NISCameraMover*, [[maybe_unused]] volatile int*) {
    asm volatile("movl 4(%esp),%edx\n\t"
        "movl 0x1c(%edx),%edx\n\t"
        "movl 8(%esp),%eax\n\t"
        "movb $1,0x2a0(%edx)\n\t"
        "movl " NFS_ASM_AT(realTimeTicks, +0x0, 0x008f82f4) ",%ecx\n\t"
        "pushl $0x84\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0,(%eax)\n\t"
        "movl %ecx,0x2ac(%edx)\n\t"
        "call " NFS_ASM_CODE(6630096) "\n\t"
        "addl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
// Each next allocation word precedes publication of the previous result.
__attribute__((naked,noipa)) void* NFS_STDCALL PublishAndAllocate(
    [[maybe_unused]] NISCameraMover*, [[maybe_unused]] unsigned,
    [[maybe_unused]] void*, [[maybe_unused]] unsigned) {
    asm volatile("movl 4(%esp),%edx\n\tmovl 8(%esp),%ecx\n\t"
        "movl 12(%esp),%eax\n\tpushl 16(%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %eax,(%edx,%ecx)\n\tcall " NFS_ASM_CODE(6630096) "\n\t"
        "addl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $16");
}
NISVectorChannel* MakeVector(void* raw, int flag) {
    if (raw == nullptr) return nullptr;
    return static_cast<NISVectorChannel*>(static_cast<void*>(
        InitializeUniformCameraMotionCurves(static_cast<CameraMotionCurves3*>(raw),
                                            static_cast<unsigned>(flag), 0x3f800000u)));
}
NISScalarChannel* MakeScalar(void* raw) {
    if (raw == nullptr) return nullptr;
    auto* channel = static_cast<NISScalarChannel*>(raw);
    channel->coefficients[0] = 0;
    channel->coefficients[1] = 0;
    channel->coefficients[2] = 0;
    channel->coefficients[3] = 0;
    channel->unk_20 = 0;
    channel->scale = 0x3f800000u;
    channel->unk_28 = 0;
    channel->unk_2a = 0;
    channel->coefficients[4] = 0;
    channel->coefficients[5] = 0;
    channel->coefficients[6] = 0;
    channel->coefficients[7] = 0;
    return channel;
}
// 0x484AC8..0x484B08: middle/last coordinates pass through x87; the finish
// arguments already exist when the first point's last rounding occurs.
__attribute__((naked,noipa)) void NFS_STDCALL SnapshotAndPrepare(
    [[maybe_unused]] NISCameraMover*, [[maybe_unused]] const void*) {
    asm volatile("movl 4(%%esp),%%ecx\n\tmovl 8(%%esp),%%edx\n\t"
        "flds 4(%%edx)\n\tflds 8(%%edx)\n\tmovl (%%edx),%%eax\n\t"
        "movl %%eax,0x110(%%ecx)\n\tfxch %%st(1)\n\tfstps 0x114(%%ecx)\n\t"
        "pushl $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fstps 0x118(%%ecx)\n\tmovl 16(%%edx),%%eax\n\tflds 20(%%edx)\n\t"
        "flds 24(%%edx)\n\tmovl %%eax,0x120(%%ecx)\n\tfxch %%st(1)\n\t"
        "fstps 0x124(%%ecx)\n\tfstps 0x128(%%ecx)\n\t"
        "call %P[prepare]\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [prepare] "i"(&PrepareNISCameraCut) : "memory");
}
// 0x47802F..0x47810C: retain all twelve cdecl words until native cleanup.
__attribute__((naked,noipa)) void NFS_STDCALL ReleaseAndReset(
    [[maybe_unused]] NISCameraMover*) {
    asm volatile(
        "pushl %esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-8\n\t"
        "movl 8(%esp),%esi\n\t"
        "pushl 0x84(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0x88(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0x8c(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0x90(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0x94(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0x98(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0x9c(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0xa0(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0xa4(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0xa8(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0xac(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "pushl 0xb0(%esi)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6630144) "\n\t"
        "movl 0x1c(%esi),%eax\n\t"
        "movl $0x3f800000,0xcc(%eax)\n\t"
        "movl 0x1c(%esi),%eax\n\t"
        "movl $0,0xc8(%eax)\n\t"
        "movl " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) ",%ecx\n\t"
        "movl 0x1c(%esi),%eax\n\t"
        "addl $48,%esp\n\t"
        ".cfi_adjust_cfa_offset -48\n\t"
        "testl %ecx,%ecx\n\t"
        "jne 1f\n\t"
        "movl $0,0xb8(%eax)\n\t"
        "1: cmpl $0," NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) "\n\t"
        "movl 0x1c(%esi),%eax\n\t"
        "jne 2f\n\t"
        "movl $0,0xb4(%eax)\n\t"
        "2: movl 0x1c(%esi),%eax\n\t"
        "movb $1,0x2a0(%eax)\n\t"
        "movl " NFS_ASM_AT(realTimeTicks, +0x0, 0x008f82f4) ",%ecx\n\t"
        "movl %ecx,0x2ac(%eax)\n\t"
        "popl %esi\n\t"
        ".cfi_restore 6\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret $4\n\t");
}
void UnwindConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.credit == 0) {
        state.credit = -1;
        Named<Plain>(&Destroy_470a10)(state.self);
    }
}
void ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    Construct_470890(state.self, reinterpret_cast<unsigned>(state.owner), 0xe);
    // 0x4846EC reads the true second incoming word after the base constructor.
    const void* const frame = reinterpret_cast<const void*>(*state.frameCell);
    state.self->table = NFS_AT(rdata_00894EE0, 0x90);
    state.self->carFrame = const_cast<void*>(frame);
    Raw(state.self, 0xd0) = 0;
    Raw(state.self, 0xd4) = 0;
    Raw(state.self, 0xd8) = 0;
    Raw(state.self, 0xdc) = 0;
    Raw(state.self, 0xe0) = 0;
    Raw(state.self, 0xe4) = 0;
    Raw(state.self, 0xe8) = 0;
    Raw(state.self, 0xec) = 0;
    Raw(state.self, 0xf0) = 0;
    Raw(state.self, 0xf4) = 0;
    Raw(state.self, 0xf8) = 0;
    Raw(state.self, 0xfc) = 0;
    Raw(state.self, 0x100) = 0;
    Raw(state.self, 0x104) = 0;
    Raw(state.self, 0x108) = 0;
    Raw(state.self, 0x10c) = 0;
    Raw(state.self, 0x110) = 0;
    Raw(state.self, 0x114) = 0;
    Raw(state.self, 0x118) = 0;
    Raw(state.self, 0x11c) = 0;
    Raw(state.self, 0x120) = 0;
    Raw(state.self, 0x124) = 0;
    Raw(state.self, 0x128) = 0;
    Raw(state.self, 0x12c) = 0;
    state.self->InitializeChannels(state.credit);
    state.self->cut = nullptr;
    state.self->eyeMode = 0;
    state.self->aimMode = 0;
    state.self->obstructed = 0;
    Raw(state.self, 0xb4) = 0;
    Raw(state.self, 0xb8) = 0;
    CameraOverlay::Hide();
    state.self->SnapshotFrameAndPrepare(frame);
    state.credit = -1;
}
void UnwindDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.credit == 0) {
        state.credit = -1;
        Named<Plain>(&Destroy_470a10)(state.self);
    }
}
void DestroyBody(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    state.self->table = NFS_AT(rdata_00894EE0, 0x90);
    state.credit = 0;
    CameraOverlay::Hide();
    state.self->ReleaseChannelsAndResetRenderer();
    state.credit = -1;
    Named<Plain>(&Destroy_470a10)(state.self);
}
}  // namespace

NISCameraMover* NISCameraMover::ConstructArgument(NISCameraMover* self, void* owner,
    const volatile unsigned& actualFrameCell) {
    Construction state{self, owner, &actualFrameCell, -1};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &state);
    return self;
}
void NISCameraMover::InitializeChannels(volatile int& baseCredit) {
    void* raw = BeginChannels(this, &baseCredit);
    auto* eyeChannelValue = MakeVector(raw, 0);
    raw = PublishAndAllocate(this, 0x84, eyeChannelValue, 0x84);
    auto* aimChannelValue = MakeVector(raw, 0);
    raw = PublishAndAllocate(this, 0x88, aimChannelValue, 0x2c);
    auto* rollChannelValue = MakeScalar(raw);
    raw = PublishAndAllocate(this, 0x8c, rollChannelValue, 0x2c);
    auto* unk_90Value = MakeScalar(raw);
    raw = PublishAndAllocate(this, 0x90, unk_90Value, 0x2c);
    auto* lensChannelValue = MakeScalar(raw);
    raw = PublishAndAllocate(this, 0x94, lensChannelValue, 0x2c);
    auto* shakeAmplitudeValue = MakeScalar(raw);
    raw = PublishAndAllocate(this, 0x98, shakeAmplitudeValue, 0x2c);
    auto* shakeFrequencyValue = MakeScalar(raw);
    raw = PublishAndAllocate(this, 0x9c, shakeFrequencyValue, 0x2c);
    auto* focusChannelValue = MakeScalar(raw);
    raw = PublishAndAllocate(this, 0xa0, focusChannelValue, 0x2c);
    auto* apertureChannelValue = MakeScalar(raw);
    raw = PublishAndAllocate(this, 0xa4, apertureChannelValue, 0x2c);
    auto* depthChannelValue = MakeScalar(raw);
    raw = PublishAndAllocate(this, 0xa8, depthChannelValue, 0x2c);
    auto* scaleChannelValue = MakeScalar(raw);
    raw = PublishAndAllocate(this, 0xac, scaleChannelValue, 0x84);
    auto* smoothingChannelValue = MakeVector(raw, 1);
    smoothingChannel = smoothingChannelValue;
}
void NISCameraMover::SnapshotFrameAndPrepare(const void* frame) {
    Raw(this, 0xd0) = 0x3f800000u;
    Raw(this, 0xd4) = 0;
    Raw(this, 0xd8) = 0;
    Raw(this, 0xdc) = 0;
    Raw(this, 0xe0) = 0;
    Raw(this, 0xe4) = 0x3f800000u;
    Raw(this, 0xe8) = 0;
    Raw(this, 0xec) = 0;
    Raw(this, 0xf0) = 0;
    Raw(this, 0xf4) = 0;
    Raw(this, 0xf8) = 0x3f800000u;
    Raw(this, 0xfc) = 0;
    Raw(this, 0x100) = 0;
    Raw(this, 0x104) = 0;
    Raw(this, 0x108) = 0;
    Raw(this, 0x10c) = 0x3f800000u;
    SnapshotAndPrepare(this, frame);
}
void NISCameraMover::ReleaseChannelsAndResetRenderer() { ReleaseAndReset(this); }
void NISCameraMover::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindDestruction, &state);
}
NISCameraMover* NISCameraMover::DeleteArgument(NISCameraMover* self,
    const volatile unsigned& actualFlags) {
    self->Destroy();
    if ((actualFlags & 1) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}
void* __attribute__((noipa)) NFS_THISCALL Construct_4846c0(void* self,
    void* owner, const void* frame) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(frame) : "memory");
    return NISCameraMover::ConstructArgument(static_cast<NISCameraMover*>(self), owner, *incoming);
}
void NFS_THISCALL Teardown_478000(void* self) { static_cast<NISCameraMover*>(self)->Destroy(); }
NISCameraMover* __attribute__((noipa)) NFS_THISCALL
NISCameraMover::DeleteFromStack(NISCameraMover* self, unsigned flags) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(flags) : "memory");
    return DeleteArgument(self, *incoming);
}
}  // namespace nfs::camera
NFS_BIND_CODE(0x004846c0, nfs::camera::Construct_4846c0);
NFS_DIAGNOSTIC_CODE(0x004846c0, nfs::camera::Construct_4846c0);
NFS_BIND_CODE(0x00478000, nfs::camera::Teardown_478000);
NFS_DIAGNOSTIC_CODE(0x00478000, nfs::camera::Teardown_478000);
NFS_BIND_CODE(0x0047b290, nfs::camera::NISCameraMover::DeleteFromStack);
NFS_DIAGNOSTIC_CODE(0x0047b290, nfs::camera::NISCameraMover::DeleteFromStack);
