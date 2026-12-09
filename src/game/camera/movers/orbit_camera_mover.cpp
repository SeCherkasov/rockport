#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/camera/movers/orbit_camera_mover.h"
#include "game/camera/controllers/camera_eye_placement.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::math {
void CrossIntoFirst(float*,const float*,const float*);
void NormaliseFourIntoThree(float*,const float*);
void* eMulVector3(void*,const void*,const void*);
void SineAndCosineFromWord(void*,void*,unsigned short);
void NFS_THISCALL PublishFrameDeltas_4700d0(void*,const void*,float);
}
namespace nfs::camera {
void* NFS_THISCALL Construct_470890(void*,unsigned,unsigned);
void NFS_THISCALL Destroy_470a10(void*);
namespace {
volatile unsigned& Raw(void* p, unsigned offset) {
    return *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(p) + offset);
}
unsigned GlobalWord(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
}  // namespace
struct OrbitCameraMover::Construction {
    OrbitCameraMover* self;
    unsigned recordIndex;
    void* const volatile* actualTarget;
    const volatile unsigned char* actualFlip;
    volatile int baseCredit;
};
struct alignas(16) OrbitCameraMover::FrameState {
    unsigned char unk_00[0x14];
    float headingSine,pitchSine,headingCosine;
    float eye[4],centre[3];
    unsigned char unk_3c[4];
    float basis[16],arm[3];
    unsigned char unk_8c[4];
    float up[3];
    unsigned char unk_9c[4];
    float offset[4];
    unsigned char unk_b0[0xc];
    float pitchCosine,frame[16];
};
OrbitCameraMover* OrbitCameraMover::Construct(unsigned recordIndex,
    void* const volatile& actualTarget,const volatile unsigned char& actualFlip) {
    Construction state{this, recordIndex, &actualTarget, &actualFlip, -1};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &state);
    return this;
}
void OrbitCameraMover::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    OrbitCameraMover* const self = state.self;
    Construct_470890(self, state.recordIndex, 0x12);
    void* const heldTarget = *state.actualTarget;
    void* const heldRenderer = self->renderer;
    self->target = heldTarget;
    self->table = NFS_AT(rdata_00894EE0);
    *reinterpret_cast<volatile unsigned char*>(
        static_cast<unsigned char*>(heldRenderer) + 0x2a0) = 1;
    const unsigned marker = GlobalWord(NFS_AT(realTimeTicks));
    // Native state0 begins after the marker read, before its publication.
    state.baseCredit = 0;
    Raw(heldRenderer, 0x2ac) = marker;
    self->ResetOrbit();
    if (*state.actualFlip != 0) self->FlipHeading();
    self->BuildFrame();
    state.baseCredit = -1;
}
void OrbitCameraMover::UnwindConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseCredit == 0) {
        state.baseCredit = -1;
        Destroy_470a10(state.self);
    }
}
void OrbitCameraMover::Destroy() {
    table = NFS_AT(rdata_00894EE0);
    Destroy_470a10(this);
}
OrbitCameraMover* OrbitCameraMover::DeleteArgument(OrbitCameraMover* self,
    const volatile unsigned& actualFlags) {
    self->Destroy();
    if ((actualFlags & 1) != 0) memory::runtime::Release(self);
    return self;
}
void OrbitCameraMover::ResetOrbit() {
    heading = 0x42b40000;
    elevation = 0x41200000;
    radius = 0x40a00000;
    offset[0] = GlobalWord(NFS_AT(data_008EE2C0));
    offset[1] = GlobalWord(NFS_AT(data_008EE2C4));
    const unsigned last = GlobalWord(NFS_AT(data_008EE2C8));
    lensAngle = 0x42b40000;
    offset[2] = last;
    rendererB4 = 0;
    rendererB8 = 0;
}
void OrbitCameraMover::ConfigureArgument(const volatile unsigned* words) {
    // Native holds each next pair before the preceding pair is published.
    unsigned a = words[0], b = words[1];
    heading = a;
    a = words[2];
    elevation = b;
    b = words[3];
    radius = a;
    a = words[4];
    offset[0] = b;
    b = words[5];
    offset[1] = a;
    a = words[6];
    offset[2] = b;
    b = words[7];
    lensAngle = a;
    a = words[8];
    rendererB4 = b;
    rendererB8 = a;
}
void OrbitCameraMover::MarkRenderer() {
    void* const heldRenderer = renderer;
    *reinterpret_cast<volatile unsigned char*>(
        static_cast<unsigned char*>(heldRenderer) + 0x2a0) = 1;
    Raw(heldRenderer, 0x2ac) = GlobalWord(NFS_AT(realTimeTicks));
}
void OrbitCameraMover::FlipHeading() {
    asm volatile("flds %0\n\tfchs\n\tfstps %0" : "+m"(heading) : : "st","memory");
}
// These two kernels preserve pending native packets and all F32 stores.
// EBX names the used scratch layout; EBP remains the compiler's CFA base.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void OrbitCameraMover::PreparePlanarOrbit(FrameState& state) {
    asm volatile(".intel_syntax noprefix\n\t"
        "mov    edi,DWORD PTR [esi+0x80]\n\t"
        "lea    eax,[edi+0x50]\n\t"
        "push   eax\n\t"
        "lea    ecx,[ebx+0x40]\n\t"
        "push   ecx\n\t"
        "call %c[copy]\n\t"
        "lea    edx,[ebx+0x60]\n\t"
        "push   edx\n\t"
        "lea    eax,[ebx+0x50]\n\t"
        "push   eax\n\t"
        "lea    ecx,[ebx+0x40]\n\t"
        "push   ecx\n\t"
        "mov    DWORD PTR [ebx+0x60],0x0\n\t"
        "mov    DWORD PTR [ebx+0x64],0x0\n\t"
        "mov    DWORD PTR [ebx+0x68],0x3f800000\n\t"
        "mov    DWORD PTR [ebx+0x6c],0x0\n\t"
        "mov    DWORD PTR [ebx+0x48],0x0\n\t"
        "mov    DWORD PTR [ebx+0x58],0x0\n\t"
        "call %c[cross]\n\t"
        "lea    edx,[ebx+0x40]\n\t"
        "push   edx\n\t"
        "lea    eax,[ebx+0x60]\n\t"
        "push   eax\n\t"
        "lea    ecx,[ebx+0x50]\n\t"
        "push   ecx\n\t"
        "call %c[cross]\n\t"
        "lea    edx,[ebx+0x40]\n\t"
        "push   edx\n\t"
        "mov    eax,edx\n\t"
        "push   eax\n\t"
        "call %c[normalise]\n\t"
        "lea    ecx,[ebx+0x50]\n\t"
        "push   ecx\n\t"
        "mov    edx,ecx\n\t"
        "push   edx\n\t"
        "call %c[normalise]\n\t"
        "lea    eax,[esi+0x90]\n\t"
        "push   eax\n\t"
        "lea    ecx,[ebx+0x40]\n\t"
        "push   ecx\n\t"
        "lea    edx,[ebx+0xa0]\n\t"
        "push   edx\n\t"
        "call %c[rotate]\n\t"
        "fld    DWORD PTR [edi+0x24]\n\t"
        "fld    DWORD PTR [edi+0x28]\n\t"
        "fld    DWORD PTR [ebx+0xa0]\n\t"
        "fadd   DWORD PTR [edi+0x20]\n\t"
        "fstp   DWORD PTR [ebx+0x30]\n\t"
        "fld    DWORD PTR [ebx+0xa4]\n\t"
        "fadd   st,st(2)\n\t"
        "fstp   DWORD PTR [ebx+0x34]\n\t"
        "fld    DWORD PTR [ebx+0xa8]\n\t"
        "fadd   st,st(1)\n\t"
        "fstp   DWORD PTR [ebx+0x38]\n\t"
        "fstp   st(0)\n\t"
        "fstp   st(0)\n\t"
        "fld    DWORD PTR [esi+0x84]\n\t"
        "fmul   DWORD PTR [" NFS_FIXED_POINT16_SCALE_ASM "]\n\t"
        "call %c[convert]\n\t"
        "mov    ecx,eax\n\t"
        "mov    eax,0xb60b60b7\n\t"
        "imul   ecx\n\t"
        "add    edx,ecx\n\t"
        "sar    edx,0x8\n\t"
        "mov    eax,edx\n\t"
        "shr    eax,0x1f\n\t"
        "add    eax,edx\n\t"
        "push   eax\n\t"
        "lea    ecx,[ebx+0x1c]\n\t"
        "push   ecx\n\t"
        "lea    edx,[ebx+0x14]\n\t"
        "push   edx\n\t"
        "call %c[sincos]\n\t"
        "add    esp,0x48\n\t"
        ".att_syntax prefix"
        : : "S"(this),"b"(&state),
          [copy] "i"(&math::CopyMatrix4x4_444fe0),[cross] "i"(&math::CrossIntoFirst),
          [normalise] "i"(&math::NormaliseFourIntoThree),[rotate] "i"(&math::eMulVector3),
          [convert] "i"(&::nfs::math::TruncateX87ToInt64),[sincos] "i"(&math::SineAndCosineFromWord)
        : "eax","ecx","edx","edi","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void OrbitCameraMover::FinishOrbitFrame(FrameState& state) {
    void* object = this;
    asm volatile(".intel_syntax noprefix\n\t"
        "fld    DWORD PTR [esi+0x88]\n\t"
        "fcomp  DWORD PTR [" NFS_ASM_AT(rdata_008945E6, +0x6, 0x008945ec) "]\n\t"
        "fnstsw ax\n\t"
        "test   ah,0x5\n\t"
        "jp .Lorbit_47738a_%=\n\t"
        "mov    DWORD PTR [esi+0x88],0x40400000\n\t"
        ".Lorbit_47738a_%=:\n\t"
        "fld    DWORD PTR [esi+0x88]\n\t"
        "fmul   DWORD PTR [" NFS_FIXED_POINT16_SCALE_ASM "]\n\t"
        "call %c[convert]\n\t"
        "mov    ecx,eax\n\t"
        "mov    eax,0xb60b60b7\n\t"
        "imul   ecx\n\t"
        "add    edx,ecx\n\t"
        "sar    edx,0x8\n\t"
        "mov    eax,edx\n\t"
        "shr    eax,0x1f\n\t"
        "add    eax,edx\n\t"
        "push   eax\n\t"
        "lea    ecx,[ebx+0xbc]\n\t"
        "push   ecx\n\t"
        "lea    edx,[ebx+0x18]\n\t"
        "push   edx\n\t"
        "call %c[sincos]\n\t"
        "lea    eax,[ebx+0x80]\n\t"
        "fld    DWORD PTR [esi+0x8c]\n\t"
        "push   eax\n\t"
        "fld    DWORD PTR [ebx+0x1c]\n\t"
        "lea    ecx,[ebx+0x40]\n\t"
        "fmul   st,st(1)\n\t"
        "push   ecx\n\t"
        "lea    edx,[ebx+0x20]\n\t"
        "push   edx\n\t"
        "fstp   DWORD PTR [ebx+0x80]\n\t"
        "fld    DWORD PTR [ebx+0x14]\n\t"
        "fmul   st,st(1)\n\t"
        "fstp   DWORD PTR [ebx+0x84]\n\t"
        "fmul   DWORD PTR [ebx+0x18]\n\t"
        "fstp   DWORD PTR [ebx+0x88]\n\t"
        "call %c[rotate]\n\t"
        "fld    DWORD PTR [ebx+0x20]\n\t"
        "lea    eax,[ebx+0x90]\n\t"
        "fadd   DWORD PTR [ebx+0x30]\n\t"
        "push   eax\n\t"
        "lea    ecx,[ebx+0x30]\n\t"
        "push   ecx\n\t"
        "fstp   DWORD PTR [ebx+0x20]\n\t"
        "lea    edx,[ebx+0x20]\n\t"
        "fld    DWORD PTR [ebx+0x24]\n\t"
        "push   edx\n\t"
        "fadd   DWORD PTR [ebx+0x34]\n\t"
        "lea    eax,[ebx+0xc0]\n\t"
        "push   eax\n\t"
        "mov    DWORD PTR [ebx+0x90],0x0\n\t"
        "fstp   DWORD PTR [ebx+0x24]\n\t"
        "mov    DWORD PTR [ebx+0x94],0x0\n\t"
        "fld    DWORD PTR [ebx+0x28]\n\t"
        "mov    DWORD PTR [ebx+0x98],0x3f800000\n\t"
        "fadd   DWORD PTR [ebx+0x38]\n\t"
        "fstp   DWORD PTR [ebx+0x28]\n\t"
        "call %c[lookat]\n\t"
        "mov    ecx,DWORD PTR [esi+0x80]\n\t"
        "add    esp,0x28\n\t"
        "add    ecx,0x20\n\t"
        "push   ecx\n\t"
        "lea    edx,[ebx+0xc0]\n\t"
        "push   edx\n\t"
        "mov    ecx,esi\n\t"
        "call %c[place]\n\t"
        "lea    eax,[ebx+0xc0]\n\t"
        "push   eax\n\t"
        "add    esi,0xb0\n\t"
        "push   esi\n\t"
        "call %c[copy]\n\t"
        "add    esp,0x8\n\t"
        ".att_syntax prefix"
        : "+S"(object) : "b"(&state),
          [copy] "i"(&math::CopyMatrix4x4_444fe0),[rotate] "i"(&math::eMulVector3),
          [convert] "i"(&::nfs::math::TruncateX87ToInt64),[sincos] "i"(&math::SineAndCosineFromWord),
          [lookat] "i"(&math::BuildLookAtMatrix),[place] "i"(&PlaceCameraEye)
        : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void OrbitCameraMover::BuildFrame() {
    static_assert(offsetof(FrameState,headingSine)==0x14);
    static_assert(offsetof(FrameState,eye)==0x20);
    static_assert(offsetof(FrameState,centre)==0x30);
    static_assert(offsetof(FrameState,basis)==0x40);
    static_assert(offsetof(FrameState,arm)==0x80);
    static_assert(offsetof(FrameState,up)==0x90);
    static_assert(offsetof(FrameState,offset)==0xa0);
    static_assert(offsetof(FrameState,pitchCosine)==0xbc);
    static_assert(offsetof(FrameState,frame)==0xc0);
    FrameState state;
    PreparePlanarOrbit(state);
    FinishOrbitFrame(state);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void OrbitCameraMover::PublishLens() {
    asm volatile("flds 0xa0(%%esi)\n\t"
        "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
        "call %c[convert]\n\t"
        "movl %%eax, %%ecx\n\t"
        "movl $0xb60b60b7, %%eax\n\t"
        "imull %%ecx\n\taddl %%ecx, %%edx\n\t"
        "movl 0x1c(%%esi), %%ecx\n\t"
        "sarl $8, %%edx\n\tmovl %%edx, %%eax\n\t"
        "shrl $31, %%eax\n\taddl %%edx, %%eax\n\t"
        "movw %%ax, 0xc4(%%ecx)"
        : : "S"(this),[convert] "i"(&::nfs::math::TruncateX87ToInt64)
        : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void OrbitCameraMover::PublishRendererWords() {
    if (GlobalWord(NFS_AT(viewStatePublicationGate)) == 0) {
        const unsigned last = rendererB8;
        void* const rig = renderer;
        Raw(rig, 0xb8) = last;
        if (GlobalWord(NFS_AT(viewStatePublicationGate)) == 0) {
            void* const freshRig = renderer;
            const unsigned first = rendererB4;
            Raw(freshRig, 0xb4) = first;
        }
    }
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void OrbitCameraMover::SubmitFrame(const volatile unsigned& actualStep) {
    asm volatile("movl (%%edi), %%eax\n\tpushl %%eax\n\t"
        "leal 0xb0(%%esi), %%ecx\n\tpushl %%ecx\n\t"
        "movl 0x1c(%%esi), %%ecx\n\tcall %c[submit]"
        : : "S"(this),"D"(&actualStep),[submit] "i"(&math::PublishFrameDeltas_4700d0)
        : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void OrbitCameraMover::UpdateArgument(const volatile unsigned& actualStep) {
    BuildFrame();
    if (GlobalWord(NFS_AT(viewStatePublicationGate)) == 0) {
        PublishLens();
        PublishRendererWords();
    }
    SubmitFrame(actualStep);
}
void* __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL ConstructOrbitCameraMover(void* self,
    unsigned recordIndex, void* target, unsigned flipWord) {
    void* const volatile* targetCell;
    const volatile unsigned* flipCell;
    asm volatile("leal %1,%0" : "=r"(targetCell) : "m"(target) : "memory");
    asm volatile("leal %1,%0" : "=r"(flipCell) : "m"(flipWord) : "memory");
    return static_cast<OrbitCameraMover*>(self)->Construct(recordIndex, *targetCell,
        *reinterpret_cast<const volatile unsigned char*>(flipCell));
}
void NFS_THISCALL DestroyOrbitCameraMover(void* self) { static_cast<OrbitCameraMover*>(self)->Destroy(); }
void* __attribute__((noipa)) NFS_THISCALL DeleteOrbitCameraMover(void* self,unsigned flags) {
    const volatile unsigned* actual;asm volatile("leal %1,%0" : "=r"(actual) : "m"(flags) : "memory");
    return OrbitCameraMover::DeleteArgument(static_cast<OrbitCameraMover*>(self),*actual);
}
void NFS_THISCALL ResetOrbitCameraMover(void* self) { static_cast<OrbitCameraMover*>(self)->ResetOrbit(); }
void __attribute__((noipa)) NFS_THISCALL ConfigureOrbitCameraMover(void* self,
    unsigned a0, [[maybe_unused]] unsigned a1, [[maybe_unused]] unsigned a2,
    [[maybe_unused]] unsigned a3, [[maybe_unused]] unsigned a4,
    [[maybe_unused]] unsigned a5, [[maybe_unused]] unsigned a6,
    [[maybe_unused]] unsigned a7, [[maybe_unused]] unsigned a8) {
    const volatile unsigned* actual;asm volatile("leal %1,%0" : "=r"(actual) : "m"(a0) : "memory");
    static_cast<OrbitCameraMover*>(self)->ConfigureArgument(actual);
}
void NFS_THISCALL MarkOrbitCameraRenderer(void* self) { static_cast<OrbitCameraMover*>(self)->MarkRenderer(); }
void NFS_THISCALL BuildOrbitCameraFrame(void* self) { static_cast<OrbitCameraMover*>(self)->BuildFrame(); }
void __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL UpdateOrbitCameraMover(void* self,unsigned step) {
    const volatile unsigned* actual;asm volatile("leal %1,%0" : "=r"(actual) : "m"(step) : "memory");
    static_cast<OrbitCameraMover*>(self)->UpdateArgument(*actual);
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0047af20,nfs::camera::ConstructOrbitCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047af20,nfs::camera::ConstructOrbitCameraMover);

NFS_BIND_CODE(0x00477240,nfs::camera::DestroyOrbitCameraMover);
NFS_DIAGNOSTIC_CODE(0x00477240,nfs::camera::DestroyOrbitCameraMover);

NFS_BIND_CODE(0x0047afb0,nfs::camera::DeleteOrbitCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047afb0,nfs::camera::DeleteOrbitCameraMover);

NFS_BIND_CODE(0x0046ba20,nfs::camera::ResetOrbitCameraMover);
NFS_DIAGNOSTIC_CODE(0x0046ba20,nfs::camera::ResetOrbitCameraMover);

NFS_BIND_CODE(0x0046ba80,nfs::camera::ConfigureOrbitCameraMover);
NFS_DIAGNOSTIC_CODE(0x0046ba80,nfs::camera::ConfigureOrbitCameraMover);

NFS_BIND_CODE(0x0046bae0,nfs::camera::MarkOrbitCameraRenderer);
NFS_DIAGNOSTIC_CODE(0x0046bae0,nfs::camera::MarkOrbitCameraRenderer);

NFS_BIND_CODE(0x00477250,nfs::camera::BuildOrbitCameraFrame);
NFS_DIAGNOSTIC_CODE(0x00477250,nfs::camera::BuildOrbitCameraFrame);

NFS_BIND_CODE(0x004774b0,nfs::camera::UpdateOrbitCameraMover);
NFS_DIAGNOSTIC_CODE(0x004774b0,nfs::camera::UpdateOrbitCameraMover);
