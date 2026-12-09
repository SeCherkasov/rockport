#if defined(__i386__)
#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/controllers/camera_track_rows.h"
#include "game/camera/controllers/camera_track_connectivity.h"
#include "game/camera/controllers/camera_track_node.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::math {
float* Subtract3IntoFirst(float*, const float*, const float*);
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
long double NFS_STDCALL TableStepAt(const char*, const void*);
}
namespace nfs::camera {
void NFS_THISCALL SampleView_47b300(void*, float*);

struct __attribute__((may_alias)) CameraTrackSampleIncoming {
    void* volatile eyeDelta;
    void* volatile lookDelta;
    void* volatile width;
    void* volatile height;
    CameraTrackNode* volatile node;
    volatile unsigned side;
    const void* volatile table;
};
static_assert(sizeof(CameraTrackSampleIncoming) == 28);
static_assert(offsetof(CameraTrackSampleIncoming, node) == 16);
namespace {
struct __attribute__((may_alias)) OutputFloat { float value; };
template<class T> const T& At(const void* p, unsigned offset) {
    return *::nfs::OpaqueAt<const T>(reinterpret_cast<unsigned>(p) + offset);
}
template<class T> T& Global(unsigned address) { return *::nfs::OpaqueAt<T>(address); }
float Constant(unsigned address) { return Global<const float>(address); }
double DoubleConstant(unsigned address) { return Global<const double>(address); }
unsigned LoadRaw(const void* p, unsigned offset) {
    unsigned word;
    __builtin_memcpy(&word, static_cast<const unsigned char*>(p) + offset, 4);
    asm volatile("" : "+r"(word) : : "memory");
    return word;
}
void StoreRaw(void* p, unsigned offset, unsigned word) {
    __builtin_memcpy(static_cast<unsigned char*>(p) + offset, &word, 4);
    asm volatile("" : : : "memory");
}
using Subtract3IntoFirstFn = float*(float*, const float*, const float*);
}

void CameraTrackNode::ReadPoint(unsigned offset, unsigned kindOffset,
                                unsigned index, void* output) {
    // LEA arithmetic is modulo 32 bits; interleaved raw loads/stores retain
    // overlapping point/output semantics and do not quiet NaN payloads.
    const unsigned row = index * 12u + offset;
    StoreRaw(output, 0, LoadRaw(this, row));
    StoreRaw(output, 4, LoadRaw(this, row + 4u));
    StoreRaw(output, 8, LoadRaw(this, row + 8u));
    if (Global<unsigned char>(reinterpret_cast<unsigned>(&::nfs::camera::CurrentCameraTrackDisplayState().directionFlip)) != 0) {
        auto* y = reinterpret_cast<OutputFloat*>(static_cast<unsigned char*>(output) + 4);
        asm volatile("flds %0; fchs; fstps %0"
                     : "+m"(y->value) : : "st", "memory");
    }
    if (At<unsigned char>(this, kindOffset) == 3) {
        SampleView_47b300(reinterpret_cast<void*>(NFS_AT(iceManagerStorage)),
                           static_cast<float*>(output));
    }
}
void CameraTrackNode::ReadEye(unsigned index, void* output) { ReadPoint(0x1c, 4, index, output); }
void CameraTrackNode::ReadLook(unsigned index, void* output) { ReadPoint(0x34, 5, index, output); }
float CameraTrackNode::Span(unsigned index) const { return At<float>(this, 0x14u + index * 4u); }

void CameraTrackNode::SampleSide(CameraTrackSampleIncoming& incoming) {
    CameraTrackNode* const node = incoming.node;
    float first[4];
    float second[4];
    first[0] = Constant(NFS_AT(sharedFloatZero));
    first[1] = Constant(NFS_AT(sharedFloatZero));
    first[2] = Constant(NFS_AT(sharedFloatZero));
    first[3] = Constant(NFS_AT(sharedFloatZero));
    second[0] = Constant(NFS_AT(sharedFloatZero));
    second[1] = Constant(NFS_AT(sharedFloatZero));
    second[2] = Constant(NFS_AT(sharedFloatZero));
    second[3] = Constant(NFS_AT(sharedFloatZero));
    long double third = Constant(NFS_AT(sharedFloatZero));
    volatile float fourth = 0.0f;

    if (node->active != 0) {
        // The body reads three stack words and never touches ecx: it is
        // stdcall with three arguments, and the object was never passed.
        auto* const neighbour = CameraTrackRows(
            static_cast<const CameraCutTrack*>(incoming.table)).StepFrom(node, incoming.side);

        bool joined = false;
        if (neighbour != nullptr && neighbour->active != 0) {
            const unsigned side = incoming.side;
            joined = CameraTrackSidesJoined(node, side, neighbour, side ^ 1u);
        }

        if (joined) {
            float low[4];
            float high[4];
            float farEdgeA[4];
            float farEdgeB[4];
            float nearEdgeA[4];
            float nearEdgeB[4];

            neighbour->ReadEye(0u, low);
            neighbour->ReadEye(1u, high);
            ::nfs::Named<Subtract3IntoFirstFn>(&::nfs::math::Subtract3IntoFirst)(farEdgeA, high, low);
            neighbour->ReadLook(0u, low);
            neighbour->ReadLook(1u, high);
            ::nfs::Named<Subtract3IntoFirstFn>(&::nfs::math::Subtract3IntoFirst)(farEdgeB, high, low);
            const volatile float farWidth =
                At<float>(neighbour, 0x50u) - At<float>(neighbour, 0x4cu);
            const volatile float farHeight =
                At<float>(neighbour, 0x58u) - At<float>(neighbour, 0x54u);

            node->ReadEye(0u, low);
            node->ReadEye(1u, high);
            ::nfs::Named<Subtract3IntoFirstFn>(&::nfs::math::Subtract3IntoFirst)(nearEdgeA, high, low);
            node->ReadLook(0u, low);
            node->ReadLook(1u, high);
            ::nfs::Named<Subtract3IntoFirstFn>(&::nfs::math::Subtract3IntoFirst)(nearEdgeB, high, low);
            const volatile float nearWidth =
                At<float>(node, 0x50u) - At<float>(node, 0x4cu);
            const volatile float nearHeight =
                At<float>(node, 0x58u) - At<float>(node, 0x54u);

            // The two steps are not read the same way, and the original says
            // so in one instruction: 0x0047F71C is `fstp DWORD PTR [esp+0x1c]`
            // -- the near step is rounded and popped, and every use below
            // reads that slot -- while 0x0047F729 is `fst DWORD PTR [esp+0x18]`,
            // a store *without* the pop. So the sum on the next instruction
            // takes the far step in full width, and only the guard at
            // 0x0047F73D and the two operations behind it take the rounded
            // one. One variable cannot hold both.
            const long double nearWide = ::nfs::math::TableStepAt(
                reinterpret_cast<const char*>(node), incoming.table);
            volatile float nearSlot = static_cast<float>(nearWide);
            const float nearStep = nearSlot;

            const long double farWide = ::nfs::math::TableStepAt(
                reinterpret_cast<const char*>(neighbour), incoming.table);
            volatile float farSlot = static_cast<float>(farWide);
            const float farStep = farSlot;

            // `fadd [esp+0x1c]` (0x0047F72D) and `fdivr [esp+0x1c]`
            // (0x0047F731) leave the quotient on the register stack, and so
            // does `fsub st,st(1)` (0x0047F73B) for its complement: both are
            // still eighty bits when the weights are built.
            long double ratio = nearStep / (farWide + nearStep);
            const long double complement = Constant(NFS_AT(sharedUnitAndBaseInterface)) - ratio;
            if (farStep > DoubleConstant(NFS_AT(rdata_008938E0))) {
                ratio = ratio / farStep * nearStep;
            }

            const float span = node->Span(incoming.side);
            // 0x0047F772 and 0x0047F778 round both weights into slots, and
            // everything downstream reads them back four bytes wide.
            volatile float farWeightSlot = static_cast<float>(span * ratio);
            const float farWeight = farWeightSlot;
            volatile float nearWeightSlot =
                static_cast<float>(span * complement);
            const float nearWeight = nearWeightSlot;

            first[0] = farEdgeA[0] * farWeight;
            first[1] = farEdgeA[1] * farWeight;
            first[2] = farEdgeA[2] * farWeight;
            ::nfs::math::MultiplyAdd3IntoFirst(first, first, nearEdgeA,
                                               nearWeight);

            second[0] = farEdgeB[0] * farWeight;
            second[1] = farEdgeB[1] * farWeight;
            second[2] = farEdgeB[2] * farWeight;
            ::nfs::math::MultiplyAdd3IntoFirst(second, second, nearEdgeB,
                                               nearWeight);

            third = static_cast<long double>(nearWeight) * nearWidth +
                    static_cast<long double>(farWeight) * farWidth;
            fourth = nearWeight * nearHeight + farWeight * farHeight;
        } else {
            float lowA[4];
            float highA[4];
            float lowB[4];
            float highB[4];

            node->ReadEye(0u, lowA);
            node->ReadEye(1u, highA);
            node->ReadLook(0u, lowB);
            node->ReadLook(1u, highB);

            const long double alongX = static_cast<long double>(highA[0]) - lowA[0];
            const long double alongY = static_cast<long double>(highA[1]) - lowA[1];
            const volatile float alongZ = highA[2] - lowA[2];
            const volatile float acrossX = highB[0] - lowB[0];
            const volatile float acrossY = highB[1] - lowB[1];
            const volatile float acrossZ = highB[2] - lowB[2];

            const float span = node->Span(incoming.side);
            first[0] = alongX * span;
            first[1] = alongY * span;
            first[2] = alongZ * span;
            second[0] = acrossX * span;
            second[1] = acrossY * span;
            second[2] = acrossZ * span;
            third = (static_cast<long double>(node->width[1]) - node->width[0]) * span;
            fourth = static_cast<float>((static_cast<long double>(node->height[1]) - node->height[0]) * span);
        }
    }

    // Outputs are borrowed original formals. Publish each vector raw, then
    // reread the next output pointer: outputs may alias those formals.
    void* out = incoming.eyeDelta;
    for (unsigned i = 0; i != 4; ++i) StoreRaw(out, i * 4u, LoadRaw(first, i * 4u));
    out = incoming.lookDelta;
    for (unsigned i = 0; i != 3; ++i) StoreRaw(out, i * 4u, LoadRaw(second, i * 4u));
    const unsigned fourthWord = LoadRaw(second, 12u);
    // 47F9C8 captures height before 47F9CB publishes W; lookDelta may
    // overlap the original height-pointer cell. Width is read afterwards.
    auto* const heightOut = static_cast<OutputFloat*>(incoming.height);
    StoreRaw(out, 12u, fourthWord);
    auto* const widthOut = static_cast<OutputFloat*>(incoming.width);
    widthOut->value = static_cast<float>(third);
    heightOut->value = fourth;
}

void NFS_THISCALL ReadCameraTrackEye(CameraTrackNode* self, unsigned index, void* output) {
    self->ReadEye(index, output);
}
void NFS_THISCALL ReadCameraTrackLook(CameraTrackNode* self, unsigned index, void* output) {
    self->ReadLook(index, output);
}
namespace {
__attribute__((noipa)) void SampleIncoming(CameraTrackSampleIncoming* incoming) {
    CameraTrackNode::SampleSide(*incoming);
}
}
__attribute__((naked)) void NFS_THISCALL SampleCameraTrackSide(
    void*, void*, void*, void*, void*, CameraTrackNode*, unsigned, const void*) {
    // Native 47F490 reloads original output/index/table cells after callbacks.
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %c[body]\n\tadd $4,%%esp\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $28"
        : : [body] "i"(&SampleIncoming) : "memory");
    __builtin_unreachable();
}
} // namespace nfs::camera
NFS_BIND_CODE(0x0047edb0, nfs::camera::ReadCameraTrackEye);
NFS_DIAGNOSTIC_CODE(0x0047edb0, nfs::camera::ReadCameraTrackEye);
NFS_BIND_CODE(0x0047ee00, nfs::camera::ReadCameraTrackLook);
NFS_DIAGNOSTIC_CODE(0x0047ee00, nfs::camera::ReadCameraTrackLook);
NFS_BIND_CODE(0x0047f490, nfs::camera::SampleCameraTrackSide);
NFS_DIAGNOSTIC_CODE(0x0047f490, nfs::camera::SampleCameraTrackSide);

#endif
