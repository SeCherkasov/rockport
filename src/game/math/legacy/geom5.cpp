#include "game/math/geometry/legacy_geometry.h"
#include "game/math/curves/camera_spring_curve.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/vectors/normalisethreeorcopy.h"
#include "core/preserve.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/math/legacy/class_008ab6b8.h"
#include "game/world/roads/roadspline.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

// The fifth slice of the band. Two families here were left where they stood:
// 0x00497a90 and 0x006e7690 take their arguments in registers the compiler
// picked for itself — eax, ecx, edx and esi, with nothing on the stack — and
// there is no attribute that says so, so guessing would be worse than
// waiting.
//
// The root series below is the game's own square root of one plus a small
// number, seven orders of it, written out as the chain of ratios the original
// carries rather than as the coefficients those ratios build. Each term is
// the one before it times the argument times a constant, which is why the
// constants are quarters and sevenths and not the eighths and sixteenths the
// closed form has.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// Three signed bytes opened out along a direction whose length is a
// sixteen-bit field times a global scale times the inch the image keeps.
void NFS_THISCALL UnpackScaledDirection(const void* self, float* result) {
    auto* const wroadsegment = static_cast<const ::nfs::ai::WRoadSegment*>(self);
    // The original reads every packed field before writing an overlapping out.
    const unsigned magnitude = wroadsegment->field_c;
    const int x = wroadsegment->field_10;
    const int y = wroadsegment->field_11;
    const int z = wroadsegment->field_12;
    const float scale =
        static_cast<float>(static_cast<int>(magnitude)) *
        NFS_OBJ(bss_009B3950) * Constant(NFS_AT_INT(earlySharedFloatOneOver127));

    result[0] = static_cast<float>(x) * scale;
    result[1] = static_cast<float>(y) * scale;
    result[2] = static_cast<float>(z) * scale;
}

// The square root of one plus the argument, to seven orders. Written as the
// original writes it: each term carried forward from the one before, and the
// whole sum added up from the last term back to the first.




// A value carried from one range into another, flat outside the first. The
// ends are not reached by the interpolating path — at either end the answer
// is the end's own value.
//
// The two tests that pick the high end read the status word through different
// masks, and only one of them lets an unordered result through. `test ah,0x41;
// jnp` at 0x00564ff9 keeps C3 and C0, and their parity falls through for
// "greater" and for "unordered" alike -- that one is `!(value <= low)` and not
// `value > low`. `test ah,0x1` at 0x00565008 keeps C0 alone, and C0 is raised
// by "less" and by "unordered" together -- that one rejects a NaN, so it is
// the plain `value >= high` and not its negation. Both are needed as written:
// a NaN low end sends the plain form to the low value where the original sends
// it to the high one, and a NaN value sends the doubly negated form the other
// way.


// Whether the second object's pair of sixteen-bit fields adds up to at least
// as much as the first's. A NaN on either side answers no.
int SecondPairNotBelowFirst(const void* first, const void* second) {
    const float scale = NFS_OBJ(sharedWritableQuarter);
    const float left =
        static_cast<float>(static_cast<int>(At<unsigned short>(first, 0x10))) *
            scale +
        static_cast<float>(static_cast<int>(At<unsigned short>(first, 0x0e))) *
            scale;
    const float right =
        static_cast<float>(static_cast<int>(At<unsigned short>(second, 0x10))) *
            scale +
        static_cast<float>(static_cast<int>(At<unsigned short>(second, 0x0e))) *
            scale;
    return right >= left ? 1 : 0;
}

// Two indexed pairs of fields agreeing to within a thousandth. A NaN in
// either difference counts as agreement, which is what the original's tests
// do and not what writing them the plain way would do.


// A unit vector out of three components, or the components themselves when
// the length does not come out positive. The copy is word for word, so a NaN
// component survives it unchanged.
float* NormaliseThreeOrCopy([[maybe_unused]] const float* source, [[maybe_unused]] float* result) {
    // Preserve the original frame, true incoming scratch words, x87 order,
    // status masks and direct wide CRT/callee boundaries.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [ecx+0x4]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fld st(0)\n\t"
        "fmul st,st(1)\n\t"
        "fld st(2)\n\t"
        "fmul st,st(3)\n\t"
        "faddp st(1),st\n\t"
        "fld st(3)\n\t"
        "fmul st,st(4)\n\t"
        "faddp st(1),st\n\t"
        "fsqrt\n\t"
        "fstp st(3)\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "fcom DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "mov eax,DWORD PTR [esp+0x8]\n\t"
        "jne L_005c6840_%=\n\t"
        "fdivr DWORD PTR [" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "]\n\t"
        "fld st(0)\n\t"
        "fmul DWORD PTR [ecx]\n\t"
        "fstp DWORD PTR [eax]\n\t"
        "fld st(0)\n\t"
        "fmul DWORD PTR [ecx+0x4]\n\t"
        "fstp DWORD PTR [eax+0x4]\n\t"
        "fmul DWORD PTR [ecx+0x8]\n\t"
        "fstp DWORD PTR [eax+0x8]\n\t"
        "ret\n\t"
        "L_005c6840_%=:\n\t"
        "mov edx,DWORD PTR [ecx]\n\t"
        "fstp st(0)\n\t"
        "mov DWORD PTR [eax],edx\n\t"
        "mov edx,DWORD PTR [ecx+0x4]\n\t"
        "mov DWORD PTR [eax+0x4],edx\n\t"
        "mov ecx,DWORD PTR [ecx+0x8]\n\t"
        "mov DWORD PTR [eax+0x8],ecx\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The gap between two of the block's fields, quartered, written out through
// the argument; and what is left before the block's own ceiling, returned.
// Anything but the second state answers nought and writes nought.
float NFS_THISCALL PublishSplitAndHeadroom(void* self, float* out) {
    auto* const object = static_cast<::nfs::math::Class_008AB6B8*>(self);
    if (object->field_14 != 2) {
        At<unsigned>(out, 0) = 0;
        return Constant(NFS_AT_INT(sharedFloatZero));
    }

    const void* const block = At<const void*>(self, 0xdc);
    const float value = (At<float>(block, 0x58) - At<float>(block, 0x5c)) *
                        Constant(NFS_AT_INT(sharedFloatQuarter));
    *out = value;

    const void* const again = At<const void*>(self, 0xdc);
    const float ceiling = At<float>(again, 0x58) - Constant(NFS_AT_INT(sharedFloat500));
    const float raised = value + object->field_120;
    // The same split as above: `fst DWORD PTR [esp+0x4]` at 0x006a033a rounds
    // the sum into the slot but keeps the wide copy for the comparison at
    // 0x006a033e; the reload at 0x006a0349 is what becomes the limit.
    volatile float slot = raised;
    const float raisedRounded = slot;

    float limit = ceiling;
    if (raised < ceiling) {
        limit = raisedRounded;
    }
    return limit - value;
}

// A point inside the object's sphere after the sphere has been pulled in by
// the margin. A margin larger than the radius answers no before anything is
// measured.
bool NFS_THISCALL PointInsideShrunkSphereBody(const void* self, const float* point,
                                          float margin) {
    const float reach = At<float>(self, 0x2c) - margin;
    if (reach < Constant(NFS_AT_INT(sharedFloatZero))) {
        return false;
    }

    const float dx = point[0] - At<float>(self, 0x20);
    const float dy = point[1] - At<float>(self, 0x24);
    const float dz = point[2] - At<float>(self, 0x28);
    return reach * reach > dx * dx + dy * dy + dz * dz;
}

// Two components brought to a length of one after the length has been divided
// by a scale. At exactly nought the answer is the first axis.


// A point walked the given fraction of the way from one to another.
void LerpThree([[maybe_unused]] float* result,
               [[maybe_unused]] const float* from,
               [[maybe_unused]] const float* to,
               [[maybe_unused]] float fraction) {
    // Keep the aligned scratch, per-use true fraction word and wide Y product.
    asm volatile(
        "pushl %%ebp\n\t"
        "movl %%esp, %%ebp\n\t"
        "andl $-16, %%esp\n\t"
        "subl $32, %%esp\n\t"
        "movl 12(%%ebp), %%eax\n\t"
        "movl 16(%%ebp), %%ecx\n\t"
        "flds (%%ecx)\n\t"
        "fsubs (%%eax)\n\t"
        "flds 4(%%ecx)\n\t"
        "fsubs 4(%%eax)\n\t"
        "flds 8(%%ecx)\n\t"
        "movl 8(%%eax), %%ecx\n\t"
        "fsubs 8(%%eax)\n\t"
        "movl %%ecx, 12(%%esp)\n\t"
        "fstps 24(%%esp)\n\t"
        "fxch %%st(1)\n\t"
        "fmuls 20(%%ebp)\n\t"
        "fstps 16(%%esp)\n\t"
        "fmuls 20(%%ebp)\n\t"
        "flds 24(%%esp)\n\t"
        "fmuls 20(%%ebp)\n\t"
        "flds 4(%%eax)\n\t"
        "flds 16(%%esp)\n\t"
        "fadds (%%eax)\n\t"
        "movl 8(%%ebp), %%eax\n\t"
        "fstps (%%eax)\n\t"
        "fadd %%st(2), %%st\n\t"
        "fstps 4(%%eax)\n\t"
        "flds 12(%%esp)\n\t"
        "fadd %%st(1), %%st\n\t"
        "fstps 8(%%eax)\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "movl %%ebp, %%esp\n\t"
        "popl %%ebp\n\t"
        "ret\n\t"
        : : : "eax", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                  "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// One step of the spring the object carries: a pull toward the target, half
// the speed taken back off it, and the state word cleared once the two ends
// have come within a millionth of each other. The state word is the whole
// control here — nought is finished, one is running, two asks for a restart.
void StepSpring(void* self) {
    // FST32 publishes speed/value but retains each wide register operand.
    StepCameraSpring(self);
}

// The thunk. 0x0076c660 and 0x00789ec0 both hold a half-built flag word in
// edx across the call and finish it afterwards with `or` and `and`. See
// core/preserve.h.
NFS_KEEP_EDX_THISCALL_R(2, bool, PointInsideShrunkSphere,
                        (const void*, const float*, float),
                        PointInsideShrunkSphereBody)

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeRoadSegmentDirectionScale() {
    NFS_OBJ(bss_009B3950) = std::bit_cast<float>(0x3bfa00fau);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x007647e0, nfs::math::UnpackScaledDirection);
NFS_DIAGNOSTIC_CODE(0x007647e0, nfs::math::UnpackScaledDirection);
NFS_BIND_CODE(0x008263e1, nfs::math::RootOfOnePlus);
NFS_DIAGNOSTIC_CODE(0x008263e1, nfs::math::RootOfOnePlus);
NFS_BIND_CODE(0x00564fb0, nfs::math::MapBetweenBounds);
NFS_DIAGNOSTIC_CODE(0x00564fb0, nfs::math::MapBetweenBounds);
NFS_BIND_CODE(0x00764f80, nfs::math::SecondPairNotBelowFirst);
NFS_DIAGNOSTIC_CODE(0x00764f80, nfs::math::SecondPairNotBelowFirst);
NFS_BIND_CODE(0x0046d200, nfs::math::FieldPairWithinTolerance);
NFS_DIAGNOSTIC_CODE(0x0046d200, nfs::math::FieldPairWithinTolerance);
NFS_BIND_CODE(0x005c67f0, nfs::math::NormaliseThreeOrCopy);
NFS_DIAGNOSTIC_CODE(0x005c67f0, nfs::math::NormaliseThreeOrCopy);
NFS_BIND_CODE(0x006a02f0, nfs::math::PublishSplitAndHeadroom);
NFS_DIAGNOSTIC_CODE(0x006a02f0, nfs::math::PublishSplitAndHeadroom);
NFS_BIND_CODE(0x00763000, nfs::math::PointInsideShrunkSphere);
NFS_DIAGNOSTIC_CODE(0x00763000, nfs::math::PointInsideShrunkSphere);
NFS_BIND_CODE(0x0045f420, nfs::math::NormalisePlanarScaled);
NFS_DIAGNOSTIC_CODE(0x0045f420, nfs::math::NormalisePlanarScaled);
NFS_BIND_CODE(0x004696c0, nfs::math::LerpThree);
NFS_DIAGNOSTIC_CODE(0x004696c0, nfs::math::LerpThree);
NFS_BIND_CODE(0x0046c550, nfs::math::StepSpring);
NFS_DIAGNOSTIC_CODE(0x0046c550, nfs::math::StepSpring);

NFS_BIND_CODE(0x0088d540, nfs::math::InitializeRoadSegmentDirectionScale);
NFS_DIAGNOSTIC_CODE(0x0088d540, nfs::math::InitializeRoadSegmentDirectionScale);
