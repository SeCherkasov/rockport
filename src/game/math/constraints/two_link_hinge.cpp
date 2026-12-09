#include "game/math/constraints/two_link_hinge.h"
#if defined(__i386__)
#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"
#endif
#include "game/math/calculation.h"

namespace nfs::math {
float AngleBetweenVectors(const float*, const float*);
Calculation NFS_MATH_STDCALL PathTurnAngle(float, float, const float*);
void AxisAngleToQuaternion(const float*, float, float*);
void MultiplyMatrix4(const float*, const float*, float*);
void MultiplyQuaternions(const float*, const float*, float*);
void NFS_MATH_THISCALL AxisAngleToRows(void*, float, float, float, float);
void NFS_MATH_THISCALL InvertRigidTransform(const void*, float*);
void NFS_MATH_THISCALL QuaternionArgsToAffine(void*, float, float, float, float, int, int, int);
void NFS_MATH_THISCALL RotateVectorByMatrix(const void*, const float*, float*);
void NFS_MATH_THISCALL TransformPointByMatrix(const void*, const float*, float*);
void NFS_MATH_STDCALL TriangleNormal(const float*, const float*, const float*, float*);
} // namespace nfs::math
namespace nfs::sweep38 {
void RotationBetweenVectors_48dc80(const float*, const float*, float*);
}

namespace nfs::math {
using HingeWord = unsigned __attribute__((may_alias));
struct TwoLinkSolveArguments {
    const void* volatile placement;
    const float* volatile target;
    float* volatile destination;
    void* volatile hinge;
    const void* volatile rest;
    const float* volatile pole;
};
struct TwoLinkPoseArguments {
    const void* volatile target;
    const unsigned char* volatile pose;
    unsigned char* volatile output;
    volatile unsigned derivePole;
    const float* volatile pole;
};
#if defined(__i386__)
static_assert(sizeof(TwoLinkSolveArguments) == 24);
static_assert(sizeof(TwoLinkPoseArguments) == 20);
#endif

namespace {
HingeWord ReadWord(const volatile void* value) {
    return *reinterpret_cast<const volatile HingeWord*>(value);
}
void WriteWord(void* value, HingeWord word) {
    *reinterpret_cast<volatile HingeWord*>(value) = word;
}
const float* Translation(const unsigned char* pose, unsigned offset) {
    return reinterpret_cast<const float*>(pose + offset + 0x30u);
}
void CopyVectorWords(float* out, const float* source) {
    WriteWord(out, ReadWord(source));
    WriteWord(out + 1, ReadWord(source + 1));
    WriteWord(out + 2, ReadWord(source + 2));
}
void CopyFloatWord(float* out, const float* source) {
    // Unlike the root point's integer copies, these six native copies execute
    // FLD/FSTP, including their signaling-NaN/status behavior.
#if defined(__i386__)
    asm volatile("flds %1; fstps %0" : "=m"(*out) : "m"(*source) : "st", "memory");
#else
    volatile Calculation widened = *source;
    *out = static_cast<float>(widened);
#endif
}

// These tails change only C++ argument types: native raw float words reach
// the existing exact providers without an intermediate FLD/FSTP transport.
#if defined(__i386__)
__attribute__((naked, noipa))
Calculation NFS_MATH_STDCALL TurnFromWords(HingeWord, HingeWord, const float*) {
    asm volatile("jmp %c[target]" : : [target] "i"(&PathTurnAngle) : "memory");
}
__attribute__((naked, noipa))
void NFS_MATH_THISCALL RowsFromWords(void*, HingeWord, HingeWord, HingeWord, HingeWord) {
    asm volatile("jmp %c[target]" : : [target] "i"(&AxisAngleToRows) : "memory");
}
__attribute__((naked, noipa))
void NFS_MATH_THISCALL AffineFromWords(void*, HingeWord, HingeWord, HingeWord, HingeWord, int, int, int) {
    asm volatile("jmp %c[target]" : : [target] "i"(&QuaternionArgsToAffine) : "memory");
}
__attribute__((naked, noipa))
void TwistFromWords(const float*, HingeWord, float*) {
    asm volatile("jmp %c[target]" : : [target] "i"(&AxisAngleToQuaternion) : "memory");
}
#else
float FloatFromWord(HingeWord word) {
    float value; __builtin_memcpy(&value,&word,4); return value;
}
Calculation TurnFromWords(HingeWord first, HingeWord second, const float* target) {
    return PathTurnAngle(FloatFromWord(first),FloatFromWord(second),target);
}
void RowsFromWords(void* matrix,HingeWord angle,HingeWord x,HingeWord y,HingeWord z) {
    AxisAngleToRows(matrix,FloatFromWord(angle),FloatFromWord(x),FloatFromWord(y),FloatFromWord(z));
}
void AffineFromWords(void* matrix,HingeWord x,HingeWord y,HingeWord z,HingeWord w,int a,int b,int c) {
    QuaternionArgsToAffine(matrix,FloatFromWord(x),FloatFromWord(y),FloatFromWord(z),FloatFromWord(w),a,b,c);
}
void TwistFromWords(const float* axis,HingeWord angle,float* out) {
    AxisAngleToQuaternion(axis,FloatFromWord(angle),out);
}
#endif
void BuildAffine(float* matrix, const float* quaternion) {
    AffineFromWords(matrix, ReadWord(quaternion), ReadWord(quaternion + 1),
        ReadWord(quaternion + 2), ReadWord(quaternion + 3), 0, 0, 0);
}

struct HingeSolution {
    alignas(16) float inverse[16];
    float localTarget[3];
    float landing[3];
    float swing[4];
    alignas(16) float turned[16];

    void EnterPlacement(TwoLinkSolveArguments& actual) {
        InvertRigidTransform(actual.placement, inverse);
        TransformPointByMatrix(inverse, actual.target, localTarget);
    }

    void BuildHinge(const TwoLinkHinge& owner, TwoLinkSolveArguments& actual) {
        // 4A804F..6A holds the three axis words across the law-of-cosines
        // callback. The later axis rotation still borrows the live field.
        const HingeWord through = ReadWord(owner.hingeAxis + 2);
        const HingeWord across = ReadWord(owner.hingeAxis + 1);
        const HingeWord lead = ReadWord(owner.hingeAxis);
        const HingeWord second = ReadWord(&owner.secondLength);
        const HingeWord first = ReadWord(&owner.firstLength);
        const Calculation radians = TurnFromWords(first, second, localTarget);
#if defined(__i386__)
        const float scale = *reinterpret_cast<const float*>(NFS_AT(sharedDegreesPerRadian));
#else
        const float scale = 57.2957763671875f;
#endif
        Calculation scaled = WithPrecision([&]<class Real>() -> Calculation {
            return static_cast<Real>(radians) * static_cast<Real>(scale);
        });
#if defined(__i386__)
        asm volatile("" : "+t"(scaled) : : "memory");
#endif
        void* const hinge = actual.hinge;
        asm volatile("" : : "r"(hinge) : "memory");
        volatile float degrees = static_cast<float>(scaled);
        RowsFromWords(hinge, ReadWord(&degrees), lead, across, through);

        const auto* rest = static_cast<const unsigned char*>(actual.rest);
        float restOffset[3];
        WriteWord(restOffset, ReadWord(rest + 0x30));
        WriteWord(restOffset + 1, ReadWord(rest + 0x34));
        WriteWord(restOffset + 2, ReadWord(rest + 0x38));
        float placed[3];
        TransformPointByMatrix(hinge, restOffset, placed);
        CopyVectorWords(landing, placed);
    }

    void BuildSwing() {
        float toward[3];
        CopyVectorWords(toward, localTarget);
        ::nfs::sweep38::RotationBetweenVectors_48dc80(landing, toward, swing);
        BuildAffine(turned, swing);
    }

    void ApplyPole(const TwoLinkHinge& owner, const float* pole) {
        float localPole[3];
        RotateVectorByMatrix(inverse, pole, localPole);
        float turnedAxis[3];
        RotateVectorByMatrix(turned, owner.hingeAxis, turnedAxis);
        float axisCopy[3];
        float poleCopy[3];
        CopyVectorWords(axisCopy, turnedAxis);
        CopyVectorWords(poleCopy, localPole);
        volatile float lean = AngleBetweenVectors(axisCopy, poleCopy);
        float twist[4];
        // The native axis is the held landing point, not the target.
        TwistFromWords(landing, ReadWord(&lean), twist);
        float composed[4];
        MultiplyQuaternions(twist, swing, composed);
        BuildAffine(turned, composed);
    }

    void Publish(TwoLinkSolveArguments& actual) {
        float* const destination = actual.destination;
        asm volatile("" : : "r"(destination) : "memory");
        MultiplyMatrix4(turned, destination, inverse);
        __builtin_memcpy(destination, inverse, 16u * sizeof(float));
    }
};

struct PoseSelection {
    unsigned root;
    unsigned middle;
    unsigned end;
    const unsigned char* pose;
    float normal[4];

    void DerivePole(const TwoLinkHinge& owner, unsigned initialRoot,
                    TwoLinkPoseArguments& actual) {
        middle = ReadWord(&owner.middleIndex) << 6;
        end = ReadWord(&owner.endIndex) << 6;
        pose = actual.pose;
        root = initialRoot << 6;
        const float* a = Translation(pose, root);
        const float* b = Translation(pose, middle);
        const float* c = Translation(pose, end);
        float first[4], second[4], third[4];
        CopyFloatWord(second, b);
        WriteWord(first, ReadWord(a));
        const HingeWord firstY = ReadWord(a + 1);
        CopyFloatWord(second + 1, b + 1);
        const HingeWord firstZ = ReadWord(a + 2);
        CopyFloatWord(second + 2, b + 2);
        WriteWord(first + 1, firstY);
        CopyFloatWord(third, c);
        WriteWord(first + 2, firstZ);
        CopyFloatWord(third + 1, c + 1);
        CopyFloatWord(third + 2, c + 2);
        WriteWord(first + 3, 0x3f800000u);
        WriteWord(second + 3, 0x3f800000u);
        WriteWord(third + 3, 0x3f800000u);
        TriangleNormal(first, second, third, normal);
    }

    void SolveDerived(const TwoLinkHinge& owner, TwoLinkPoseArguments& actual) {
        unsigned char* const output = actual.output;
        asm volatile("" : : "r"(output) : "memory");
        // Only root is reloaded after TriangleNormal; pose/middle/end stay held.
        const unsigned freshRoot = ReadWord(&owner.rootIndex) << 6;
        const void* const target = actual.target;
        TwoLinkHinge::SolveEntry(&owner, pose + freshRoot,
            static_cast<const float*>(target), reinterpret_cast<float*>(output + freshRoot),
            output + middle, output + end, normal);
    }
};
} // namespace

void TwoLinkHinge::Solve(TwoLinkSolveArguments& actual) const {
    HingeSolution solution;
    solution.EnterPlacement(actual);
    solution.BuildHinge(*this, actual);
    solution.BuildSwing();
    const float* const pole = actual.pole;
    if (pole != nullptr) solution.ApplyPole(*this, pole);
    solution.Publish(actual);
}

void TwoLinkHinge::ApplyToPose(TwoLinkPoseArguments& actual) const {
    // 4A9BF0 reads only the low byte of original S16, before rootIndex.
    const unsigned char derive = *reinterpret_cast<const volatile unsigned char*>(&actual.derivePole);
    const unsigned initialRoot = ReadWord(&rootIndex);
    if (derive != 0) {
        PoseSelection selected;
        selected.DerivePole(*this, initialRoot, actual);
        selected.SolveDerived(*this, actual);
        return;
    }
    const float* const pole = actual.pole;
    const unsigned end = ReadWord(&endIndex) << 6;
    unsigned char* const output = actual.output;
    const unsigned middle = ReadWord(&middleIndex) << 6;
    const unsigned root = initialRoot << 6;
    const void* const target = actual.target;
    const unsigned char* const pose = actual.pose;
    SolveEntry(this, pose + root, static_cast<const float*>(target),
        reinterpret_cast<float*>(output + root), output + middle, output + end, pole);
}

struct TwoLinkHingeEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static void Solve(const TwoLinkHinge* self, TwoLinkSolveArguments* actual) {
        self->Solve(*actual);
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Pose(const TwoLinkHinge* self, TwoLinkPoseArguments* actual) {
        self->ApplyToPose(*actual);
    }
};
#if defined(__i386__)
#define HINGE_BORROW_ENTRY(target, cleanup) \
    asm volatile("leal 4(%%esp),%%eax; pushl %%eax; .cfi_adjust_cfa_offset 4;" \
                 "pushl %%ecx; .cfi_adjust_cfa_offset 4; call %c[run];" \
                 "addl $8,%%esp; .cfi_adjust_cfa_offset -8; ret $" #cleanup \
                 : : [run] "i"(target) : "memory")
__attribute__((naked)) void NFS_MATH_THISCALL TwoLinkHinge::SolveEntry(
    const TwoLinkHinge*, const void*, const float*, float*, void*, const void*, const float*) {
    HINGE_BORROW_ENTRY(&TwoLinkHingeEntries::Solve, 24);
}
__attribute__((naked)) void NFS_MATH_THISCALL TwoLinkHinge::ApplyToPoseEntry(
    const TwoLinkHinge*, const void*, const unsigned char*, unsigned char*, unsigned, const float*) {
    HINGE_BORROW_ENTRY(&TwoLinkHingeEntries::Pose, 20);
}
#undef HINGE_BORROW_ENTRY
#else
void TwoLinkHinge::SolveEntry(const TwoLinkHinge* self, const void* placement,
    const float* target, float* destination, void* hinge, const void* rest, const float* pole) {
    TwoLinkSolveArguments args{placement,target,destination,hinge,rest,pole};
    self->Solve(args);
}
void TwoLinkHinge::ApplyToPoseEntry(const TwoLinkHinge* self, const void* target,
    const unsigned char* pose, unsigned char* output, unsigned derivePole, const float* pole) {
    TwoLinkPoseArguments args{target,pose,output,derivePole,pole};
    self->ApplyToPose(args);
}
#endif
} // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x004a8020, nfs::math::TwoLinkHinge::SolveEntry);
NFS_DIAGNOSTIC_CODE(0x004a8020, nfs::math::TwoLinkHinge::SolveEntry);
NFS_BIND_CODE(0x004a9bf0, nfs::math::TwoLinkHinge::ApplyToPoseEntry);
NFS_DIAGNOSTIC_CODE(0x004a9bf0, nfs::math::TwoLinkHinge::ApplyToPoseEntry);

#endif
