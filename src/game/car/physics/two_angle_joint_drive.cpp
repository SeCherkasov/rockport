#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/physics/two_angle_joint.h"
#include "game/car/physics/articulation_binding.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void ComposeQuaternions(const float*, const float*, float*);
void TransformVector_401670(const void*, const void*, void*);
} // namespace nfs::math
namespace nfs::attrib {
void Normalise4_4884a0(const float*, float*);
} // namespace nfs::attrib

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Scalar = float __attribute__((may_alias));
using OrientationQuery = const float* NFS_THISCALL(void*);
using MatrixQuery = const void* NFS_THISCALL(void*);
using VectorPublication = void NFS_THISCALL(void*, const float*);

struct AnchorMotionCallbacks {
    void* unused00;
    VectorPublication* place;
    void* unused08[4];
    MatrixQuery* matrix;
    void* unused1c;
    OrientationQuery* orientation;
    VectorPublication* setOrientation;
};
static_assert(offsetof(AnchorMotionCallbacks, place) == 4);
static_assert(offsetof(AnchorMotionCallbacks, matrix) == 0x18);
static_assert(offsetof(AnchorMotionCallbacks, orientation) == 0x20);
static_assert(offsetof(AnchorMotionCallbacks, setOrientation) == 0x24);
static_assert(offsetof(ArticulationAnchor, pointWords) == 4);
static_assert(offsetof(ArticulationAnchor, body) == 0x10);

const AnchorMotionCallbacks* Callbacks(void* body) {
    return *reinterpret_cast<const AnchorMotionCallbacks* const volatile*>(body);
}
const volatile Scalar& Constant(unsigned address) {
    return *reinterpret_cast<const volatile Scalar*>(address);
}
const float* ReadVector(const volatile Word* actual) {
    return reinterpret_cast<const float*>(*actual);
}

struct TurnCapture {
    ArticulationAnchor* anchor;
    void* body;
    const AnchorMotionCallbacks* table;
};

// 48B193..48B1D6: angle is read before the anchor. The original S4 anchor
// word becomes rounded-angle scratch before any callback. FSIN retains the
// wide product, whereas FCOS reloads that rounded original stack word.
TurnCapture CaptureTurn(volatile Word* incoming, float* turn) {
    const auto& first = Constant(NFS_AT(sharedGeneralHalf));
    const auto& second = Constant(NFS_AT(turnConversionScales));
    const auto& zero = Constant(NFS_AT(sharedFloatZero));
    TurnCapture held;
    asm volatile("flds 16(%[actual])\n\tfmuls %[first]\n\t"
                 "movl (%[actual]),%[anchor]\n\t"
                 "movl 16(%[anchor]),%[body]\n\t"
                 "fmuls %[second]\n\tmovl (%[body]),%[table]\n\t"
                 "fsts (%[actual])\n\tfsin\n\tflds (%[actual])\n\tfcos\n\t"
                 "fstps 12(%[turn])\n\tflds %[zero]\n\tfmul %%st(1),%%st\n\t"
                 "fsts 0(%[turn])\n\tfxch %%st(1)\n\t"
                 "fstps 4(%[turn])\n\tfstps 8(%[turn])"
                 : [anchor] "=&r"(held.anchor), [body] "=&r"(held.body),
                   [table] "=&r"(held.table)
                 : [actual] "r"(incoming), [turn] "r"(turn),
                   [first] "m"(first), [second] "m"(second), [zero] "m"(zero)
                 : "st", "st(1)", "memory");
    return held;
}

// 48B244..48B27D: point is read from original S16 after TransformVector.
// The body reload follows the first FLD. Z rounds into the transform scratch
// and is copied raw before X and Y are published into the turn's own XYZ.
void* CapturePlacement(const volatile Word* incoming, ArticulationAnchor* anchor,
                       float* transformed, float* turn) {
    Word pointOrRoundedZ;
    asm volatile("movl 12(%[actual]),%[point]\n\tflds 0(%[point])\n\t"
                 "movl 16(%[anchor]),%[anchor]\n\tfsubs 0(%[offset])\n\t"
                 "flds 4(%[point])\n\tfsubs 4(%[offset])\n\t"
                 "flds 8(%[point])\n\tfsubs 8(%[offset])\n\t"
                 "fstps 8(%[offset])\n\tmovl 8(%[offset]),%[point]\n\t"
                 "fxch %%st(1)\n\tmovl %[point],8(%[turn])\n\t"
                 "fstps 0(%[turn])\n\tfstps 4(%[turn])"
                 : [point] "=&r"(pointOrRoundedZ), [anchor] "+&r"(anchor)
                 : [actual] "r"(incoming),
                   [offset] "r"(transformed), [turn] "r"(turn)
                 : "st", "st(1)", "st(2)", "memory");
    return anchor;
}
} // namespace

struct TwoAngleJoint::AnchorDrive {
    volatile Word* incoming;
    TurnCapture held;
    alignas(16) float turn[4];
    alignas(16) float result[4];
    alignas(16) float scratch[4];

    void CaptureTurnAndBody() {
        held = CaptureTurn(incoming, turn);
    }

    void ComposeAndPublishOrientation() {
        const float* current = held.table->orientation(held.body);
        const float* second = ReadVector(incoming + 2);
        math::ComposeQuaternions(current, second, result);
        math::ComposeQuaternions(result, turn, scratch);
        const float* first = ReadVector(incoming + 1);
        math::ComposeQuaternions(scratch, first, result);
        attrib::Normalise4_4884a0(result, result);
        Callbacks(held.body)->setOrientation(held.body, result);
    }

    void TransformAnchor() {
        void* body = held.anchor->body;
        const void* matrix = Callbacks(body)->matrix(body);
        const auto* point = const_cast<const unsigned*>(held.anchor->pointWords);
        math::TransformVector_401670(point, matrix, scratch);
    }

    void PublishPlacement() {
        void* body = CapturePlacement(incoming, held.anchor, scratch, turn);
        Callbacks(body)->place(body, turn);
    }
};

struct TwoAngleJointDriveEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static void Run(volatile Word* incoming) {
        TwoAngleJoint::AnchorDrive state;
        state.incoming = incoming;
        state.CaptureTurnAndBody();
        state.ComposeAndPublishOrientation();
        state.TransformAnchor();
        state.PublishPlacement();
    }
};

__attribute__((naked)) void NFS_THISCALL TwoAngleJoint::DriveAnchor(
    TwoAngleJoint*, ArticulationAnchor*, const float*, const float*,
    const float*, float) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %c[run]\n\taddl $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret $20"
                 : : [run] "i"(&TwoAngleJointDriveEntries::Run) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x0048b190, nfs::car::TwoAngleJoint::DriveAnchor);
NFS_DIAGNOSTIC_CODE(0x0048b190, nfs::car::TwoAngleJoint::DriveAnchor);
