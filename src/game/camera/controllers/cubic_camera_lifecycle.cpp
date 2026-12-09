#include "game/time/published_clock_ticks.h"
#include "game/memory/pools/fast_memory.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/camera/controllers/cameramover.h"
#include "game/camera/controllers/camera_motion_curves.h"

#include "core/hook.h"
#include "core/x87.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { void* NFS_THISCALL CameraAnchor_GetPov(void*, unsigned); }
namespace nfs::math {
void NFS_THISCALL PublishViewportMetrics(void*, void*);
void NormaliseThree(float*, const float*);
}
namespace nfs::world { void* NFS_THISCALL Construct_46f360(void*, unsigned); }
namespace nfs::sweep25 { void* NFS_THISCALL tCubic3D_GetVal(void*, unsigned*); }
namespace nfs::shape {
template<unsigned, unsigned, unsigned> void* NFS_THISCALL CopyThreeOut(void*, void*);
}

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void*, const void*);

// The first word is captured before constructing the base. All other words
// remain borrowed: base/receiver callbacks may change the incoming packet.
struct __attribute__((may_alias)) CubicCameraConstructionArguments {
    volatile unsigned record;
    void* volatile anchor;
    volatile unsigned mode;
    volatile unsigned settled;
    volatile unsigned carried;
    volatile unsigned mirrored;
    volatile unsigned tag;
};
static_assert(sizeof(CubicCameraConstructionArguments) == 28);

struct CubicCameraConstructionFrame {
    float tuning[44];
    alignas(16) float placement[16];
    alignas(16) float inverse[16];
    float placed[3], placedFar[3], aimed[3], aimedFar[3];
    float span[3], across[3], apart[3];
};

namespace {
struct Construction {
    CubicCameraMover* self;
    const CubicCameraConstructionArguments* arguments;
    volatile int credit;
};
struct Destruction {
    CubicCameraMover* self;
    volatile int credit;
};
using DeleteList = void NFS_THISCALL(void*, unsigned);

// These small call seams retain publications made while an outgoing packet
// is pending. EBP anchors CFA through each callback; no ESP-derived operand
// is allowed to name the object or the borrowed argument cells.
template<unsigned Offset>
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* PublishReceiverAndAllocate(CubicCameraMover* self, void* receiver) {
    void* next;
    asm volatile("pushl $0x84\n\t"
                 "movl %%edi,%c[offset](%%esi)\n\t"
                 "call %c[allocate]\n\taddl $4,%%esp"
                 : "=a"(next)
                 : "S"(self), "D"(receiver), [offset] "i"(Offset),
                   [allocate] "i"(static_cast<void* (*)(unsigned)>(&memory::runtime::Allocate))
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return next;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* PublishUpAndAllocateList(CubicCameraMover* self, void* receiver) {
    void* block;
    auto* pool = reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool));
    asm volatile("pushl $0\n\tpushl $0x30\n\t"
                 "movl %%edi,0x94(%%esi)\n\t"
                 "call %c[allocate]"
                 : "=a"(block), "+c"(pool)
                 : "S"(self), "D"(receiver), [allocate] "i"(&memory::FastMemAlloc)
                 : "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return block;
}

// Publish the returned list (which may differ from its raw allocation), then
// leave only the base cleanup armed before entering the receiver callbacks.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishListAndRefresh(Construction& state, void* list,
                           CubicCameraConstructionFrame& frame,
                           const CameraReceiverRecord* kind) {
    struct Packet {
        CubicCameraMover* self;
        void* list;
        float* placement;
        const CameraReceiverRecord* kind;
        const CameraReceiverTuning* tuning;
        volatile int* credit;
    } packet{state.self, list, frame.placement, kind,
             reinterpret_cast<const CameraReceiverTuning*>(frame.tuning), &state.credit};
    asm volatile("pushl $1\n\t"
                 "movl 0(%%esi),%%ecx\n\t"
                 "movl 4(%%esi),%%eax\n\tmovl %%eax,0xe0(%%ecx)\n\t"
                 "pushl 16(%%esi)\n\tpushl 12(%%esi)\n\tpushl 8(%%esi)\n\t"
                 "movl 20(%%esi),%%eax\n\tmovl $0,(%%eax)\n\t"
                 "call %c[refresh]"
                 : : "S"(&packet), [refresh] "i"(&RefreshCubicCameraReceivers)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void InitializeRoll(CameraMotionCurve* receiver, const float& sampledValue) {
    if (receiver == nullptr) return;
    // Native FLD32 precedes the first head store and FSTP32 follows it.
    asm volatile("flds %0\n\tmovl $0,(%1)\n\tfstps 0x24(%1)"
                 : : "m"(sampledValue), "r"(receiver) : "memory", "st");
    receiver->currentSlopeWord = 0;
    receiver->targetValueWord = 0;
    receiver->targetSlopeWord = 0;
    receiver->unknown20 = 0;
    receiver->phase = 0;
    receiver->tag = 1;
    receiver->ClearCoefficients();
}
void MirrorInverse(float* matrix) {
    for (unsigned row = 0; row != 4; ++row) {
        // FCHS, rather than a raw sign-bit xor, keeps the native x87 load
        // and store behavior for signaling NaNs.
        asm volatile("flds %0\n\tfchs\n\tfstps %0\n\t"
                     "flds %1\n\tfchs\n\tfstps %1"
                     : "+m"(matrix[row * 4]), "+m"(matrix[row * 4 + 1]) : : "st");
    }
}
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
unsigned Word(const float& value) { return __builtin_bit_cast(unsigned, value); }
unsigned char Flag(const volatile unsigned& cell) {
    return *reinterpret_cast<const volatile unsigned char*>(&cell);
}
long double Wide(float value) { return value; }

// The settled byte is read after BOTH normalization callbacks but before the
// four pending cdecl words are discarded and before any mover reset stores.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned char NormalizeDirections(CubicCameraConstructionFrame& frame,
                                  const volatile unsigned& actualSettled) {
    unsigned settled;
    asm volatile("pushl %%esi\n\tpushl %%esi\n\tcall %c[normalize]\n\t"
                 "pushl %%edi\n\tpushl %%edi\n\tcall %c[normalize]\n\t"
                 "movzbl (%%ebx),%%eax\n\taddl $16,%%esp"
                 : "=a"(settled)
                 : "S"(frame.across), "D"(frame.apart), "b"(&actualSettled),
                   [normalize] "i"(&math::NormaliseThree)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return static_cast<unsigned char>(settled);
}
unsigned CompareFloat(long double value, unsigned address) {
    unsigned status;
    asm volatile("fcomps %2\n\tfnstsw %%ax"
                 : "=a"(status)
                 : "t"(value), "m"(*reinterpret_cast<const volatile float*>(address))
                 : "cc", "st");
    return status;
}

// The five frees retain their cdecl words until the owned-list pointer has
// been read. A free callback can change a later receiver or that list pointer.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* ReleaseReceivers(Destruction& state) {
    void* list;
    asm volatile("pushl 0x94(%%esi)\n\tmovl $0,(%%ebx)\n\tcall %c[release]\n\t"
                 "pushl 0x84(%%esi)\n\tcall %c[release]\n\t"
                 "pushl 0x88(%%esi)\n\tcall %c[release]\n\t"
                 "pushl 0x8c(%%esi)\n\tcall %c[release]\n\t"
                 "pushl 0x90(%%esi)\n\tcall %c[release]\n\t"
                 "movl 0xe0(%%esi),%%eax\n\taddl $20,%%esp"
                 : "=a"(list)
                 : "S"(state.self), "b"(&state.credit), [release] "i"(&memory::runtime::Release)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return list;
}

__attribute__((noipa))
CubicCameraMover* ConstructIncoming(CubicCameraMover* self,
                                   const CubicCameraConstructionArguments* incoming) {
    return self->Construct(*incoming);
}
} // namespace

void CubicCameraMover::InitializeConstructionState(
    const CubicCameraConstructionArguments& incoming) {
    auto* const self = static_cast<volatile CubicCameraMover*>(this);
    const unsigned mode = incoming.mode;
    void* const anchor = incoming.anchor;
    self->field_98 = mode;
    self->field_9c = mode;
    const unsigned char carried = Flag(incoming.carried);
    self->receiverAnchor = anchor;
    const unsigned char tag = Flag(incoming.tag);
    const unsigned char mirrored = Flag(incoming.mirrored);
    self->field_a3 = tag;
    self->field_a0 = carried == 0;
    self->field_a1 = mirrored;
    *reinterpret_cast<volatile CameraMotionWord*>(this) = NFS_AT(rdata_00894CC8);
    self->field_a2 = 0;
    const auto* const clock = reinterpret_cast<const volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
    self->requestStamp = *clock + 0xffffe0c0u;
    self->enclosureStamp = *clock + 0xffffe700u;
    self->field_b0 = *clock + 0xffffe890u;
}

CameraMotionCurves3* CubicCameraMover::AllocateConstructionReceivers(CubicCameraConstructionFrame& frame) {
    auto* roll = static_cast<CameraMotionCurve*>(memory::runtime::Allocate(0x2c));
    InitializeRoll(roll, frame.tuning[2]);
    auto* eye = static_cast<CameraMotionCurves3*>(PublishReceiverAndAllocate<0x84>(this, roll));
    if (eye != nullptr) eye = InitializeUniformCameraMotionCurves(eye, 1, Word(frame.tuning[0]));
    auto* look = static_cast<CameraMotionCurves3*>(PublishReceiverAndAllocate<0x88>(this, eye));
    if (look != nullptr) look = InitializeUniformCameraMotionCurves(look, 1, Word(frame.tuning[1]));
    auto* aim = static_cast<CameraMotionCurves3*>(PublishReceiverAndAllocate<0x8c>(this, look));
    if (aim != nullptr) aim = InitializeXYZCameraMotionCurves(aim, 1, &frame.tuning[40]);
    auto* up = static_cast<CameraMotionCurves3*>(PublishReceiverAndAllocate<0x90>(this, aim));
    if (up != nullptr) up = InitializeXYZCameraMotionCurves(up, 1, &frame.tuning[40]);
    // Publication of up waits until the pool packet is pending.
    return up;
}

void CubicCameraMover::SeedConstructionPose(CubicCameraConstructionFrame& frame) {
    InvertRigidTransform_6bde60(frame.inverse, frame.placement);
    if (static_cast<volatile CubicCameraMover*>(this)->field_a1 != 0) MirrorInverse(frame.inverse);
    CameraMotionCurves3* const look = lookReceiver;
    CameraMotionCurve* const roll = rollReceiver;
    CameraMotionCurves3* const eye = eyeReceiver;
    void* const anchor = receiverAnchor;
    math::PublishViewportMetrics(this, roll);
    SeedEyeCubic_468c50(this, reinterpret_cast<tCubic3D*>(eye), frame.inverse,
                       static_cast<const float*>(anchor));
    SeedLookCubic_468d30(this, reinterpret_cast<tCubic3D*>(look), frame.inverse,
                        static_cast<const float*>(anchor));
}

void CubicCameraMover::FinishConstructionPlacement(CubicCameraConstructionFrame& frame,
    const volatile unsigned& actualSettled) {
    sweep25::tCubic3D_GetVal(eyeReceiver, reinterpret_cast<unsigned*>(frame.placed));
    sweep25::tCubic3D_GetVal(lookReceiver, reinterpret_cast<unsigned*>(frame.placedFar));
    shape::CopyThreeOut<8, 0x34, 0x60>(eyeReceiver, frame.aimed);
    shape::CopyThreeOut<8, 0x34, 0x60>(lookReceiver, frame.aimedFar);
    for (unsigned axis = 0; axis != 3; ++axis) {
        frame.span[axis] = Narrow(Wide(frame.aimed[axis]) - frame.placed[axis]);
        frame.across[axis] = Narrow(Wide(frame.placedFar[axis]) - frame.placed[axis]);
        frame.apart[axis] = Narrow(Wide(frame.aimedFar[axis]) - frame.aimed[axis]);
    }
    const unsigned char settled = NormalizeDirections(frame, actualSettled);
    auto* const words = reinterpret_cast<volatile CameraMotionWord*>(this);
    words[0xc8 / 4] = 0;
    words[0xc4 / 4] = 0;
    words[0xc0 / 4] = 0;
    words[0xd4 / 4] = 0;
    words[0xd0 / 4] = 0;
    words[0xdc / 4] = 0;
    words[0xd8 / 4] = 0;
    if (settled != 0) {
        const long double reach = SquareRoot(
            (Wide(frame.span[2]) * frame.span[2] + Wide(frame.span[1]) * frame.span[1]) +
             Wide(frame.span[0]) * frame.span[0]);
        if ((CompareFloat(reach, NFS_AT(rdata_008946DC)) & 0x4100u) != 0) {
            const long double alignment =
                (Wide(frame.apart[2]) * frame.across[2] + Wide(frame.apart[1]) * frame.across[1]) +
                 Wide(frame.apart[0]) * frame.across[0];
            const unsigned bits = CompareFloat(alignment, NFS_AT(rdata_00895288));
            if ((bits & 0x0500u) != 0x0100u && (bits & 0x0500u) != 0x0400u) {
                words[0xb4 / 4] = 0x3f800000;
                return;
            }
        }
    }
    upReceiver->Rewind();
    rollReceiver->Rewind();
    eyeReceiver->Rewind();
    lookReceiver->Rewind();
}

void CubicCameraMover::ConstructOperation(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    CubicCameraMover* const self = state.self;
    const auto& incoming = *state.arguments;
    const unsigned record = incoming.record;
    Construct_470890(self, record, 1);
    self->InitializeConstructionState(incoming);
    // Native credit0 starts immediately before the first anchor callback.
    const unsigned mode = static_cast<volatile CubicCameraMover*>(self)->field_98;
    void* const anchor = self->receiverAnchor;
    state.credit = 0;
    *reinterpret_cast<volatile CameraMotionWord*>(&self->field_b4) = 0;
    static_cast<volatile CubicCameraMover*>(self)->field_a4 = 1;
    const auto* const kind = static_cast<const CameraReceiverRecord*>(attrib::CameraAnchor_GetPov(anchor, mode));
    CubicCameraConstructionFrame frame;
    const unsigned currentMode = static_cast<volatile CubicCameraMover*>(self)->field_98;
    void* const sample = reinterpret_cast<void*>(NFS_AT(data_008EE02C, 0x14) + currentMode * 0x14u);
    CubicCameraSampleTable::ReadPose(sample, frame.tuning, 0.0f);
    CameraMotionCurves3* const up = self->AllocateConstructionReceivers(frame);
    void* list = PublishUpAndAllocateList(self, up);
    // Native credit1's extra action is 467930, a proved bare RET. It neither
    // frees the raw block nor destroys any receiver, even on constructor failure.
    state.credit = 1;
    if (list != nullptr) list = world::Construct_46f360(list, 5);
    PublishListAndRefresh(state, list, frame, kind);
    self->SeedConstructionPose(frame);
    self->FinishConstructionPlacement(frame, incoming.settled);
    state.credit = -1;
}
void CubicCameraMover::CleanupConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.credit < 0) return;
    state.credit = -1;
    Destroy_470a10(state.self);
}
CubicCameraMover* CubicCameraMover::Construct(const CubicCameraConstructionArguments& incoming) {
    Construction state{this, &incoming, -1};
    platform::RunWithRuntimeCleanup(ConstructOperation, CleanupConstruction, &state);
    return this;
}

void CubicCameraMover::DestroyOperation(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    *reinterpret_cast<volatile CameraMotionWord*>(state.self) = NFS_AT(rdata_00894CC8);
    void* const list = ReleaseReceivers(state);
    if (list != nullptr) {
        auto* const table = *static_cast<DeleteList***>(list);
        (*table)(list, 1);
    }
    state.credit = -1;
    Destroy_470a10(state.self);
}
void CubicCameraMover::CleanupDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.credit < 0) return;
    state.credit = -1;
    Destroy_470a10(state.self);
}
void CubicCameraMover::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyOperation, CleanupDestruction, &state);
}

__attribute__((naked, noipa))
CubicCameraMover* NFS_THISCALL ConstructCubicCameraMover(
    CubicCameraMover*, unsigned, void*, unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %c[body]\n\taddl $8,%%esp\n\t"
                 "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $28"
                 : : [body] "i"(&ConstructIncoming) : "memory");
}
void NFS_THISCALL Destroy_474100(void* self) {
    static_cast<CubicCameraMover*>(self)->Destroy();
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00481bd0, nfs::camera::ConstructCubicCameraMover);
NFS_DIAGNOSTIC_CODE(0x00481bd0, nfs::camera::ConstructCubicCameraMover);
NFS_BIND_CODE(0x00474100, nfs::camera::Destroy_474100);
NFS_DIAGNOSTIC_CODE(0x00474100, nfs::camera::Destroy_474100);

NFS_BIND_CODE(0x0047aa00,
    nfs::memory::DeleteOwnedStorage<0x0047aa00, &nfs::camera::Destroy_474100>);
NFS_DIAGNOSTIC_CODE(0x0047aa00,
    nfs::memory::DeleteOwnedStorage<0x0047aa00, &nfs::camera::Destroy_474100>);
