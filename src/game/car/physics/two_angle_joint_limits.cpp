#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/physics/two_angle_joint.h"
#include "game/car/physics/articulation_binding.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void TransformVector_401670(const void*, const void*, void*);
void ComposeQuaternions(const float*, const float*, float*);
void RotateByQuaternion(const void*, const void*, void*);
long double TableAngleScrubbed(float, float);
bool NFS_THISCALL ApplyPairCorrection_48b290(void*, const void*, const void*,
                                             const void*, float, const void*,
                                             const void*);
} // namespace nfs::math

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Scalar = float __attribute__((may_alias));
using VectorQuery = const float* NFS_THISCALL(void*);
using MatrixQuery = const void* NFS_THISCALL(void*);

struct LimitMotionCallbacks {
    VectorQuery* position;
    void* unused04[5];
    MatrixQuery* matrix;
    void* unused1c;
    VectorQuery* orientation;
};
static_assert(offsetof(ArticulationAnchor, pointWords) == 4);
static_assert(offsetof(ArticulationAnchor, body) == 0x10);
static_assert(offsetof(LimitMotionCallbacks, matrix) == 0x18);
static_assert(offsetof(LimitMotionCallbacks, orientation) == 0x20);

template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
const LimitMotionCallbacks* Callbacks(void* body) {
    return *reinterpret_cast<const LimitMotionCallbacks* const volatile*>(body);
}
const volatile Scalar& Constant(unsigned address) {
    return *reinterpret_cast<const volatile Scalar*>(address);
}
unsigned Raw(const float* cell) {
    return *reinterpret_cast<const volatile Word*>(cell);
}
void StoreRaw(float* cell, unsigned word) {
    *reinterpret_cast<volatile Word*>(cell) = word;
}

// 48C2A5..48C2EC: Z is published first, then X and Y. The matrix table
// is held after the last addition and before any rounded local output.
const LimitMotionCallbacks* BuildLocal(const volatile Word* anchor,
                                       const volatile Word* axis,
                                       void* body, float* local) {
    const auto* a = reinterpret_cast<const volatile Scalar*>(anchor);
    const auto* b = reinterpret_cast<const volatile Scalar*>(axis);
    const LimitMotionCallbacks* table;
    asm volatile("flds %[ax]\n\tfadds %[bx]\n\t"
                 "flds %[ay]\n\tfadds %[by]\n\t"
                 "flds %[az]\n\tfadds %[bz]\n\t"
                 "movl (%[body]),%[table]\n\t"
                 "fstps %[z]\n\tfxch %%st(1)\n\tfstps %[x]\n\tfstps %[y]"
                 : [table] "=&r"(table), [x] "=m"(local[0]),
                   [y] "=m"(local[1]), [z] "=m"(local[2])
                 : [ax] "m"(a[0]), [ay] "m"(a[1]), [az] "m"(a[2]),
                   [bx] "m"(b[0]), [by] "m"(b[1]), [bz] "m"(b[2]),
                   [body] "r"(body)
                 : "st", "st(1)", "st(2)", "memory");
    return table;
}

// 48C2FF..48C33A: the original S4 pointer is read only after the first
// wide sum and before the second. Only the third sum is rounded before place.
const float* CaptureOffset(const float* turned, const float* position,
                           const volatile Word* actualPlace, float* offset) {
    const float* place;
    float roundedZ;
    asm volatile("flds %[tx]\n\tfadds %[px]\n\t"
                 "movl (%[actual]),%[place]\n\t"
                 "flds %[ty]\n\tfadds %[py]\n\t"
                 "flds %[tz]\n\tfadds %[pz]\n\tfstps %[rounded]\n\t"
                 "fxch %%st(1)\n\tfsubs 0(%[place])\n\tfstps %[x]\n\t"
                 "fsubs 4(%[place])\n\tfstps %[y]\n\t"
                 "flds %[rounded]\n\tfsubs 8(%[place])\n\tfstps %[z]"
                 : [place] "=&r"(place), [rounded] "=m"(roundedZ),
                   [x] "=m"(offset[0]), [y] "=m"(offset[1]), [z] "=m"(offset[2])
                 : [tx] "m"(turned[0]), [ty] "m"(turned[1]), [tz] "m"(turned[2]),
                   [px] "m"(position[0]), [py] "m"(position[1]),
                   [pz] "m"(position[2]), [actual] "r"(actualPlace)
                 : "st", "st(1)", "st(2)", "memory");
    return place;
}

// Quaternion W is copied as a word. XYZ retain native FLD/FCHS/FSTP32.
unsigned FirstInverse(const float* relative, float* inverse,
                       const volatile unsigned& mode) {
    unsigned w;
    unsigned heldMode;
    asm volatile("flds %[x]\n\tmovl %[w],%[heldw]\n\tfchs\n\tfstps %[ix]\n\t"
                 "flds %[y]\n\tfchs\n\tfstps %[iy]\n\t"
                 "flds %[z]\n\tfchs\n\tfstps %[iz]\n\t"
                 "movl %[mode],%[heldmode]\n\tmovl %[heldw],%[iw]"
                 : [heldw] "=&r"(w), [heldmode] "=&r"(heldMode),
                   [ix] "=m"(inverse[0]), [iy] "=m"(inverse[1]),
                   [iz] "=m"(inverse[2]), [iw] "=m"(inverse[3])
                 : [x] "m"(relative[0]), [y] "m"(relative[1]),
                   [z] "m"(relative[2]), [w] "m"(relative[3]), [mode] "m"(mode)
                 : "st", "memory");
    return heldMode;
}
void UpdatedInverse(const float* relative, float* inverse) {
    unsigned w;
    asm volatile("flds %[x]\n\tmovl %[w],%[heldw]\n\tfchs\n\tfstps %[ix]\n\t"
                 "flds %[y]\n\tmovl %[heldw],%[iw]\n\tfchs\n\tfstps %[iy]\n\t"
                 "flds %[z]\n\tfchs\n\tfstps %[iz]"
                 : [heldw] "=&r"(w), [ix] "=m"(inverse[0]),
                   [iy] "=m"(inverse[1]), [iz] "=m"(inverse[2]),
                   [iw] "=m"(inverse[3])
                 : [x] "m"(relative[0]), [y] "m"(relative[1]),
                   [z] "m"(relative[2]), [w] "m"(relative[3])
                 : "st", "memory");
}

// 48C3BA..48C3F3: sine is rounded before scaling Y/Z, while cosine
// consumes the retained wide angle. Mode is read between the two FMULs.
unsigned BuildTwist(long double angle, const volatile unsigned& mode,
                     float* twist) {
    const auto& first = Constant(NFS_AT(sharedFloatNegativeHalf));
    const auto& second = Constant(NFS_AT(turnConversionScales));
    const auto& zero = Constant(NFS_AT(sharedFloatZero));
    unsigned heldMode;
    unsigned sineWord;
    float sine;
    asm volatile("fmuls %[first]\n\tmovl %[mode],%[heldmode]\n\tfmuls %[second]\n\t"
                 "fld %%st(0)\n\tfsin\n\tfstps %[sine]\n\t"
                 "movl %[sine],%[sineword]\n\tfcos\n\t"
                 "movl %[sineword],%[x]\n\tfstps %[w]\n\t"
                 "flds %[sine]\n\tfmuls %[zero]\n\tfsts %[y]\n\tfstps %[z]"
                 : [heldmode] "=&r"(heldMode), [sineword] "=&r"(sineWord),
                   [sine] "=m"(sine), [x] "=m"(twist[0]),
                   [y] "=m"(twist[1]), [z] "=m"(twist[2]), [w] "=m"(twist[3])
                 : "t"(angle), [first] "m"(first), [second] "m"(second),
                   [zero] "m"(zero), [mode] "m"(mode)
                 : "st", "st(1)", "memory");
    return heldMode;
}

// 48C408..48C444: lean sine keeps the wide angle; cosine uses the F32
// FST copy. X/Y both receive the same wide product before sine is stored.
void BuildLean(long double angle, float* lean) {
    const auto& first = Constant(NFS_AT(sharedGeneralHalf));
    const auto& second = Constant(NFS_AT(turnConversionScales));
    const auto& zero = Constant(NFS_AT(sharedFloatZero));
    float roundedAngle;
    asm volatile("fmuls %[first]\n\tfmuls %[second]\n\tfsts %[rounded]\n\t"
                 "fsin\n\tflds %[rounded]\n\tfcos\n\tfstps %[w]\n\t"
                 "flds %[zero]\n\tfmul %%st(1),%%st\n\tfsts %[x]\n\t"
                 "fstps %[y]\n\tfstps %[z]"
                 : [rounded] "=m"(roundedAngle), [x] "=m"(lean[0]),
                   [y] "=m"(lean[1]), [z] "=m"(lean[2]), [w] "=m"(lean[3])
                 : "t"(angle), [first] "m"(first), [second] "m"(second),
                   [zero] "m"(zero)
                 : "st", "st(1)", "memory");
}

// Keep the native status masks, fresh upper reload, wide negative lower
// bound and F32 publication of only the selected correction amount.
unsigned SelectCorrection(long double angle, const volatile float& upper,
                            const volatile float& lower, unsigned& amountWord) {
    unsigned status;
    unsigned selected;
    asm volatile("fcoms %[upper]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjne 1f\n\t"
                 "flds %[upper]\n\tfsub %%st(1),%%st\n\tfstps %[amount]\n\t"
                 "fstp %%st(0)\n\tmovl $1,%[selected]\n\tjmp 3f\n"
                 "1:\n\tflds %[lower]\n\tfchs\n\tfld %%st(1)\n\tfcomp %%st(1)\n\t"
                 "fnstsw %%ax\n\ttestb $5,%%ah\n\tjp 2f\n\t"
                 "fsub %%st(1),%%st\n\tfstps %[amount]\n\tfstp %%st(0)\n\t"
                 "movl $2,%[selected]\n\tjmp 3f\n"
                 "2:\n\tfstp %%st(0)\n\tfstp %%st(0)\n\txorl %[selected],%[selected]\n3:"
                 : "=&a"(status), [selected] "=&r"(selected),
                   [amount] "=m"(amountWord)
                 : "t"(angle), [upper] "m"(upper), [lower] "m"(lower)
                 : "st", "st(1)", "st(2)", "memory", "cc");
    return selected;
}
} // namespace

struct TwoAngleJoint::Limits {
    TwoAngleJoint* joint;
    const volatile Word* actualPlace;
    void* firstBody;
    void* secondBody;
    const float* place;
    const float* orientation;
    const float* ownQuaternion;
    unsigned mode;
    alignas(16) float position[3];
    alignas(16) float local[3];
    alignas(16) float turned[4];
    alignas(16) float offset[3];
    alignas(16) float relative[4];
    alignas(16) float inverse[4];

    void CaptureBodiesAndAnchor() {
        ArticulationAnchor* const second = Held(joint->secondAnchor);
        ArticulationAnchor* const first = Held(joint->firstAnchor);
        firstBody = Held(first->body);
        secondBody = Held(second->body);
        const float* const source = Callbacks(secondBody)->position(secondBody);
        const unsigned x = Raw(source);
        const unsigned y = Raw(source + 1);
        const unsigned z = Raw(source + 2);
        StoreRaw(position + 2, z);
        StoreRaw(position, x);
        StoreRaw(position + 1, y);
        ArticulationAnchor* const anchor = Held(joint->secondAnchor);
        const LimitMotionCallbacks* const table = BuildLocal(
            anchor->pointWords, joint->axisWords, secondBody, local);
        const void* const matrix = table->matrix(secondBody);
        math::TransformVector_401670(local, matrix, turned);
        place = Held(CaptureOffset(turned, position, actualPlace, offset));
    }

    void CaptureRelativeFrame() {
        orientation = Held(Callbacks(firstBody)->orientation(firstBody));
        ownQuaternion = Held(reinterpret_cast<const float*>(
            reinterpret_cast<unsigned>(joint) + 4u));
        math::ComposeQuaternions(ownQuaternion, orientation, relative);
        mode = FirstInverse(relative, inverse, joint->limitMode);
    }

    void CompensateMode() {
        if (mode == 0u) {
            return;
        }
        alignas(16) float axis[3] = {0.0f, 0.0f, 0.0f};
        math::RotateByQuaternion(inverse, offset, axis);
        alignas(16) float twist[4];
        const unsigned freshMode = BuildTwist(
            math::TableAngleScrubbed(axis[1], axis[2]), joint->limitMode, twist);
        if (freshMode == 2u) {
            alignas(16) float lean[4];
            BuildLean(math::TableAngleScrubbed(axis[1], axis[0]), lean);
            math::ComposeQuaternions(twist, lean, twist);
        }
        alignas(16) float combined[4];
        math::ComposeQuaternions(twist, ownQuaternion, combined);
        math::ComposeQuaternions(combined, orientation, relative);
        UpdatedInverse(relative, inverse);
    }

    void EnforceAngle() {
        math::RotateByQuaternion(inverse, offset, offset);
        unsigned amountWord;
        const unsigned selected = SelectCorrection(
            math::TableAngleScrubbed(offset[0], offset[2]),
            joint->firstLimit, joint->secondLimit, amountWord);
        if (selected == 0u) {
            return;
        }
        const unsigned rowOffset = selected == 1u ? 0x14u : 0x2cu;
        const auto* const row = reinterpret_cast<const unsigned char*>(joint) + rowOffset;
        const float amount = *reinterpret_cast<const Scalar*>(&amountWord);
        math::ApplyPairCorrection_48b290(joint, row, row + 0xcu,
                                         place, amount, relative, inverse);
    }
};

struct TwoAngleJointLimitsEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static void Run(TwoAngleJoint* joint, const volatile Word* actualPlace) {
        if (joint->enabled == 0u) {
            return;
        }
        TwoAngleJoint::Limits state;
        state.joint = joint;
        state.actualPlace = actualPlace;
        state.CaptureBodiesAndAnchor();
        state.CaptureRelativeFrame();
        state.CompensateMode();
        state.EnforceAngle();
    }
};

__attribute__((naked))
void NFS_THISCALL TwoAngleJoint::EnforceLimits(TwoAngleJoint*, const float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[run]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&TwoAngleJointLimitsEntries::Run) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x0048c270, nfs::car::TwoAngleJoint::EnforceLimits);
NFS_DIAGNOSTIC_CODE(0x0048c270, nfs::car::TwoAngleJoint::EnforceLimits);
