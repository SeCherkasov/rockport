#include "game/math/geometry/geometry_kernels.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/tableangle.h"
#include "game/camera/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL ClampCurveEnds(void* self, float limit);
void NFS_THISCALL PublishSlopeIfSteep(void* self, float limit);
}  // namespace nfs::math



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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// A word read that is a copy of the bytes rather than an access through a
// type, the mirror of ::nfs::StoreWord. The records these move hold floats,
// and reading them as `unsigned` lvalues would be the same aliasing fault the
// store side avoids.
inline unsigned LoadWord(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// The one instruction, not a call: there is no libm beside the game, and a
// square root spelled any other way in C++ reaches for one.
inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// 0x00487500. How far along a direction a point inside a sphere is from
// leaving it, and zero when it is not inside.
//
// Nothing comes in on the stack but the radius: the centre is in eax, the
// point in edx and the direction in ecx, which is MSVC handing out arguments
// in registers outside any convention it can name. `NFS_REGPARM3` says the
// same three in the same order.
//
// The quadratic is the ordinary one for a direction of unit length, so the
// first coefficient is one and the two that remain are the doubled projection
// and how far outside the sphere the point is. That second one decides the
// answer before anything is rooted: at zero or above the point is on or beyond
// the surface and the answer is a flat zero. Below it the two roots straddle
// zero, and the one taken is the far one, which is the way out.
//
// Both tests are written as the original's, negation and all: `ah & 1` set
// means less *or* unordered, so a coefficient that does not compare goes on to
// the root rather than answering zero.
long double NFS_REGPARM3 DistanceToSphereExit_487500(const float* centre,
                                                      const float* point,
                                                      const float* direction,
                                                      float radius) {
    return geometry::SphereExit(centre,point,direction,radius);
}

// 0x0046C3E0. One step of a value settling towards a target along a cubic --
// the Hermite through the value and its rate at both ends -- with the state of
// the settle held in the object itself.
//
// The word at +0x28 says what to do: two means the cubic has still to be laid
// out, one means it is laid out already, and anything else means there is
// nothing to settle and the call does nothing at all. Laying it out reads the
// value at +0x00 and its rate at +0x04 as the near end, +0x08 and +0x0C as the
// far one, and leaves the four coefficients at +0x10 through +0x1C in the
// order they are used: cube, square, rate, value.
//
// Two shapers hang off the ends. Each is called only when its argument is
// above zero, and each is a member function of the same object -- the original
// leaves the object in ecx across the call, and `ret 4` on both says the
// argument is the only thing on the stack.
//
// The step forward is by a fraction of the whole duration at +0x24. Past one
// the settle is over: the value and the rate become the far end's exactly,
// the fraction is pinned at one and the state is cleared. The last two lines
// are the cubic and its slope, and the slope shares the first product with it
// rather than forming it again.
void SettleAlongCubic_46c3e0(void* self, float step, float lead_shape,
                             float trail_shape) {
    const short state = At<short>(self, 0x28);

    if (state != 1) {
        if (state != 2) {
            return;
        }

        // Written as a word because the fraction is read back as a float
        // below: the same four bytes through two types is what `make types`
        // is for.
        ::nfs::StoreWord(self, 0x20, 0u);
        if (At<short>(self, 0x2a) == 0) {
            At<short>(self, 0x28) = 1;
        }

        if (lead_shape > Constant(NFS_AT_INT(sharedFloatZero))) {
            ::nfs::Named<void NFS_THISCALL(void*, float)>(&::nfs::math::PublishSlopeIfSteep)(
                self, lead_shape);
        }

        const long double span =
            At<float>(self, 0x8) - static_cast<long double>(At<float>(self, 0x0));
        const long double rates =
            At<float>(self, 0xc) + static_cast<long double>(At<float>(self, 0x4));

        ::nfs::StoreWord(self, 0x1c, LoadWord(self, 0x0));
        ::nfs::StoreWord(self, 0x18, LoadWord(self, 0x4));

        At<float>(self, 0x10) = static_cast<float>(rates - (span + span));

        const long double rate_here = At<float>(self, 0x4);
        At<float>(self, 0x14) = static_cast<float>(
            (span * Constant(NFS_AT_INT(rdata_008945E6, __builtin_offsetof(::nfs::copy::Rdata_008945E6, field_06))) - At<float>(self, 0xc)) -
            (rate_here + rate_here));

        if (trail_shape > Constant(NFS_AT_INT(sharedFloatZero))) {
            ::nfs::Named<void NFS_THISCALL(void*, float)>(&::nfs::math::ClampCurveEnds)(
                self, trail_shape);
        }
    }

    const long double reached = step / static_cast<long double>(At<float>(self, 0x24)) +
                                At<float>(self, 0x20);
    At<float>(self, 0x20) = static_cast<float>(reached);

    if (reached > Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
        ::nfs::StoreWord(self, 0x0, LoadWord(self, 0x8));
        ::nfs::StoreWord(self, 0x4, LoadWord(self, 0xc));
        ::nfs::StoreWord(self, 0x20, 0x3f800000u);
        At<short>(self, 0x28) = 0;
    }

    const long double fraction = At<float>(self, 0x20);
    const long double cubic = fraction * At<float>(self, 0x10);
    const long double square = At<float>(self, 0x14);

    At<float>(self, 0x0) = static_cast<float>(
        ((cubic + square) * fraction + At<float>(self, 0x18)) * fraction +
        At<float>(self, 0x1c));

    At<float>(self, 0x4) = static_cast<float>(
        (cubic * Constant(NFS_AT_INT(rdata_008945E6, __builtin_offsetof(::nfs::copy::Rdata_008945E6, field_06))) + (square + square)) * fraction +
        At<float>(self, 0x18));
}

// 0x0045DDF0. Arc tangent of two numbers, answered as the same binary angle,
// and the arguments come in the order across then up -- the first is the one
// the angle is measured from.
//
// Both signs are taken off and remembered as a quadrant in two bits: the low
// bit says the across was negative, and a negative up flips both. The four
// tails at the end are that quadrant put back -- the angle itself, its
// negative, half a turn less it, and half a turn more it.
//
// With the signs gone the smaller of the two is divided by the larger, so the
// ratio never leaves nought to one and one table serves both cases: past a
// right angle the answer is a right angle less what the table says. That table
// at 0x008ECB70 is read *backwards* -- the index is subtracted from the
// address rather than added to it -- which is how the original wrote it.
//
// Where neither is larger the two are equal, and the answer is an eighth of a
// turn unless both are nought. That last test is the one place a value which
// is not a number is answered deliberately: `ah & 0x44` even covers both the
// unordered case and the plainly unequal one, and both give the eighth turn.
short ArcTangent_45ddf0(float across, float up) {
    int quadrant = 0;
    if (across < Constant(NFS_AT_INT(sharedFloatZero))) {
        quadrant = 1;
        across = -across;
    }
    long double rise = up;
    if (up < Constant(NFS_AT_INT(sharedFloatZero))) {
        quadrant ^= 3;
        rise = -rise;
    }

    // Opaque, or GCC folds the halved base into a literal of its own: the
    // subscript is doubled by the addressing mode as (eax,eax,1), so it keeps
    // 0x008ECB70/2 = 0x004765B8 instead, and that is an address the original
    // never names.
    const unsigned short* table = angle_tables::ArcTangentSamples();
    asm("" : "+r"(table));

    int raw;
    if (across > rise) {
        const int index =
            static_cast<int>(rise / across * Constant(NFS_AT_INT(rdata_00894234)));
        raw = table[-index];
    } else if (rise > across) {
        const int index =
            static_cast<int>(across / rise * Constant(NFS_AT_INT(rdata_00894234)));
        raw = 0x4000 - table[-index];
    } else {
        raw = rise == Constant(NFS_AT_INT(sharedFloatZero)) ? 0 : 0x2000;
    }

    if (quadrant == 0) {
        return static_cast<short>(raw);
    }
    if (quadrant == 3) {
        return static_cast<short>(-raw);
    }
    if (quadrant == 1) {
        return static_cast<short>(0x8000 - raw);
    }
    return static_cast<short>(raw + 0x8000);
}

// 0x00460000. How far a point lies from a length of line, in two dimensions
// and with the height ignored: the point is the first argument, and the line
// runs from the second to the third.
//
// Both ends are measured from the same corner, the run is measured and then
// made a unit long by 0x0045F3C0, and the point's offset is split into how far
// it lies *along* the run and how far it lies *across* it. Behind the near end
// and past the far one the answer is the plain distance to that end; between
// them it is the across on its own, taken without its sign.
//
// The length and the along are rounded to singles where the original spills
// them and kept at register width where it does not, because the two are
// compared against each other and the answer at the ends is built out of both.
long double bDistToLine(const float* point,const float* base,const float* other) {
    return geometry::DistanceToLine2D(point,base,other);
}

// 0x0046BDC0. One step of a cubic curve between two ends: the value at +0x00
// with its slope at +0x04, the value aimed at at +0x08 with its slope at
// +0x0C, the four coefficients at +0x10..+0x1C, how far along at +0x20 and how
// long the whole run takes at +0x24.
//
// The half word at +0x28 says what to do. Two means the run has just been
// asked for: the coefficients are worked out here, the two limits are handed
// to 0x0046BC80 and 0x0046BCE0 when they are given, and the half word becomes
// one unless the one at +0x2A says otherwise. One means a run already under
// way, and the body starts at the step. Anything else does nothing at all.
//
// Reaching the end sets the value to what was aimed at, the slope to the slope
// aimed at, and the half word back to nought -- and still answers the curve at
// exactly one, which is the same thing.
void NFS_THISCALL StepCurve_46bdc0([[maybe_unused]] void* self,
                                   [[maybe_unused]] float step,
                                   [[maybe_unused]] float speed_limit,
                                   [[maybe_unused]] float accel_limit) {
    // Preserve the original x87 graph, true formal words and status gates.
    asm volatile(
        "movswl 0x28(%%ecx), %%eax\n\t"
        "decl %%eax\n\t"
        "je .LStepCurve_46bdc0_46be4e_%=\n\t"
        "decl %%eax\n\t"
        "jne .LStepCurve_46bdc0_46bec9_%=\n\t"
        "cmpw $0x0, 0x2a(%%ecx)\n\t"
        "movl $0x0, 0x20(%%ecx)\n\t"
        "jne .LStepCurve_46bdc0_46bde6_%=\n\t"
        "movw $0x1, 0x28(%%ecx)\n\t"
        ".LStepCurve_46bdc0_46bde6_%=:\n\t"
        "flds 0x8(%%esp)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .LStepCurve_46bdc0_46be01_%=\n\t"
        "movl 0x8(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "call " NFS_ASM_CODE(4635776) "\n\t"
        ".LStepCurve_46bdc0_46be01_%=:\n\t"
        "flds 0x8(%%ecx)\n\t"
        "movl (%%ecx), %%eax\n\t"
        "fsubs (%%ecx)\n\t"
        "movl 0x4(%%ecx), %%edx\n\t"
        "flds 0xc(%%ecx)\n\t"
        "movl %%eax, 0x1c(%%ecx)\n\t"
        "fadds 0x4(%%ecx)\n\t"
        "movl %%edx, 0x18(%%ecx)\n\t"
        "fld %%st(1)\n\t"
        "fadd %%st(0), %%st(0)\n\t"
        "fsubrp %%st(0), %%st(1)\n\t"
        "fstps 0x10(%%ecx)\n\t"
        "fmuls " NFS_ASM_AT(rdata_008945E6, +0x6, 0x008945ec) "\n\t"
        "fsubs 0xc(%%ecx)\n\t"
        "flds 0x4(%%ecx)\n\t"
        "fadd %%st(0), %%st(0)\n\t"
        "fsubrp %%st(0), %%st(1)\n\t"
        "fstps 0x14(%%ecx)\n\t"
        "flds 0xc(%%esp)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .LStepCurve_46bdc0_46be4e_%=\n\t"
        "movl 0xc(%%esp), %%edx\n\t"
        "pushl %%edx\n\t"
        "call " NFS_ASM_CODE(4635872) "\n\t"
        ".LStepCurve_46bdc0_46be4e_%=:\n\t"
        "flds 0x24(%%ecx)\n\t"
        "movl $0x3f800000, %%edx\n\t"
        "fcomps " NFS_ASM_AT(rdata_00894584, +0x0, 0x00894584) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .LStepCurve_46bdc0_46be72_%=\n\t"
        "flds 0x4(%%esp)\n\t"
        "fdivs 0x24(%%ecx)\n\t"
        "fadds 0x20(%%ecx)\n\t"
        "fstps 0x20(%%ecx)\n\t"
        "jmp .LStepCurve_46bdc0_46be75_%=\n\t"
        ".LStepCurve_46bdc0_46be72_%=:\n\t"
        "movl %%edx, 0x20(%%ecx)\n\t"
        ".LStepCurve_46bdc0_46be75_%=:\n\t"
        "flds 0x20(%%ecx)\n\t"
        "fcomps " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .LStepCurve_46bdc0_46be99_%=\n\t"
        "movl 0x8(%%ecx), %%eax\n\t"
        "movl %%edx, 0x20(%%ecx)\n\t"
        "movl 0xc(%%ecx), %%edx\n\t"
        "movl %%eax, (%%ecx)\n\t"
        "movl %%edx, 0x4(%%ecx)\n\t"
        "movw $0x0, 0x28(%%ecx)\n\t"
        ".LStepCurve_46bdc0_46be99_%=:\n\t"
        "flds 0x20(%%ecx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x10(%%ecx)\n\t"
        "fld %%st(0)\n\t"
        "fadds 0x14(%%ecx)\n\t"
        "fmul %%st(2), %%st(0)\n\t"
        "fadds 0x18(%%ecx)\n\t"
        "fmul %%st(2), %%st(0)\n\t"
        "fadds 0x1c(%%ecx)\n\t"
        "fstps (%%ecx)\n\t"
        "fmuls " NFS_ASM_AT(rdata_008945E6, +0x6, 0x008945ec) "\n\t"
        "flds 0x14(%%ecx)\n\t"
        "fadd %%st(0), %%st(0)\n\t"
        "faddp %%st(0), %%st(1)\n\t"
        "fmul %%st(1), %%st(0)\n\t"
        "fadds 0x18(%%ecx)\n\t"
        "fstps 0x4(%%ecx)\n\t"
        "fstp %%st(0)\n\t"
        ".LStepCurve_46bdc0_46bec9_%=:\n\t"
        "ret $0xc\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                  "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00486EC0. Turns the point it is given by the object's matrix at +0x40,
// adds a share of the squared parts of the turn to the three numbers at +0x80,
// scales each by the three at +0xBC, and hands the result to 0x00486BD0.
//
// The share is the object's number at +0xD0 against the sum of two of the
// three squares -- the pair that leaves out the axis being written -- which is
// how a spread widens across an axis and not along it.
//
// Where the original spills a partial sum to a four-byte slot before using it
// again, the value is rounded here too: the first of the three is carried at
// register width to the end, the other two are not, and that difference is the
// original's, not a slip.
void NFS_THISCALL TurnAndCompose_486ec0(void* self, const float* point,
                                        void* result) {
    float spread[3];
    ::nfs::StoreWord(spread, 0x0, LoadWord(self, 0x80));
    ::nfs::StoreWord(spread, 0x4, LoadWord(self, 0x84));
    ::nfs::StoreWord(spread, 0x8, LoadWord(self, 0x88));

    float local[3];
    ::nfs::StoreWord(local, 0x0, LoadWord(point, 0x0));
    ::nfs::StoreWord(local, 0x4, LoadWord(point, 0x4));
    ::nfs::StoreWord(local, 0x8, LoadWord(point, 0x8));

    float turned[3];
    ::nfs::CodeAt<void(const float*, const void*, float*)>(0x00401670u)(
        local, static_cast<unsigned char*>(self) + 0x40, turned);

    const long double weight = At<float>(self, 0xd0);
    const long double across = static_cast<long double>(turned[0]) * turned[0];
    const long double up = static_cast<long double>(turned[1]) * turned[1];
    const long double along = static_cast<long double>(turned[2]) * turned[2];

    const float pair_across = static_cast<float>(along + up);
    const float pair_up = static_cast<float>(along + across);
    const long double pair_along = across + up;

    const float share_across =
        static_cast<float>(static_cast<long double>(pair_across) * weight);
    const float share_up =
        static_cast<float>(static_cast<long double>(pair_up) * weight);
    const long double share_along = weight * pair_along;

    const long double widened_across =
        static_cast<long double>(spread[0]) + share_across;
    const float widened_up =
        static_cast<float>(static_cast<long double>(spread[1]) + share_up);
    const float widened_along =
        static_cast<float>(static_cast<long double>(spread[2]) + share_along);

    ::nfs::StoreWord(spread, 0x0,
                     static_cast<float>(widened_across * At<float>(self, 0xbc)));
    ::nfs::StoreWord(
        spread, 0x4,
        static_cast<float>(static_cast<long double>(widened_up) *
                           At<float>(self, 0xc0)));
    ::nfs::StoreWord(
        spread, 0x8,
        static_cast<float>(static_cast<long double>(widened_along) *
                           At<float>(self, 0xc4)));

    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, void*)>(0x00486bd0u)(
        spread, self, result);
}

// 0x00418860. Answers a direction across the one it is given: the way that is
// at right angles both to it and to straight up, made a unit long, and turned
// to the side the last argument points.
//
// Nothing is written at all when the last argument is no longer than nothing.
// Its length is measured before anything else and asked of 0x005C5E80, and a
// length of exactly nothing -- or less, which the measure cannot answer, but
// the test is written that way -- ends the body there.
//
// The cross is against straight up, and the original writes it out with the
// multiplications by nought still in it rather than dropping the terms. They
// are kept: a multiplication by nought is not nothing when what it multiplies
// is not a number.
//
// The arguments at the second and fourth places are never read. The body is
// cdecl and the caller clears the stack, so what they are does not matter
// here; they are named for what is known about them, which is nothing.
void SideDirection_418860(float* into, unsigned unread_second,
                          const float* along, unsigned unread_fourth,
                          const float* measure) {
    (void)unread_second;
    (void)unread_fourth;

    const long double across = At<float>(measure, 0x0);
    const long double up = At<float>(measure, 0x4);
    const long double along_axis = At<float>(measure, 0x8);
    const float squared = static_cast<float>(
        across * across + up * up + along_axis * along_axis);

    if (!(::nfs::Named<long double(float)>(&::nfs::math::SquareRootRaw)(squared) >
          Constant(NFS_AT_INT(sharedFloatZero)))) {
        return;
    }

    float turned[3];
    ::nfs::Named<float*(const float*, float*)>(
        &::nfs::math::NormaliseIntoGated)(along, turned);

    const long double first = turned[0];
    const long double second = turned[1];
    const long double third = turned[2];

    const float made_across = static_cast<float>(
        third - second * Constant(NFS_AT_INT(sharedFloatZero)));
    const float made_up = static_cast<float>(
        first * Constant(NFS_AT_INT(sharedFloatZero)) - third * Constant(NFS_AT_INT(sharedFloatZero)));
    const float made_along = static_cast<float>(
        second * Constant(NFS_AT_INT(sharedFloatZero)) - first);

    float made[3];
    ::nfs::StoreWord(made, 0x0, made_across);
    ::nfs::StoreWord(made, 0x4, made_up);
    ::nfs::StoreWord(made, 0x8, made_along);

    const long double facing =
        static_cast<long double>(made[1]) * At<float>(measure, 0x4) +
        static_cast<long double>(made[0]) * At<float>(measure, 0x0);
    if (facing + static_cast<long double>(made[2]) * At<float>(measure, 0x8) <
        Constant(NFS_AT_INT(sharedFloatZero))) {
        ::nfs::StoreWord(made, 0x0,
                         static_cast<float>(static_cast<long double>(made[0]) *
                                            Constant(NFS_AT_INT(earlySharedFloatNegativeOne))));
        ::nfs::StoreWord(made, 0x4,
                         static_cast<float>(static_cast<long double>(made[1]) *
                                            Constant(NFS_AT_INT(earlySharedFloatNegativeOne))));
        ::nfs::StoreWord(made, 0x8,
                         static_cast<float>(static_cast<long double>(made[2]) *
                                            Constant(NFS_AT_INT(earlySharedFloatNegativeOne))));
    }

    ::nfs::StoreWord(into, 0x0, LoadWord(made, 0x0));
    ::nfs::StoreWord(into, 0x4, LoadWord(made, 0x4));
    ::nfs::StoreWord(into, 0x8, LoadWord(made, 0x8));
    ::nfs::Named<float*(const float*, float*)>(
        &::nfs::math::NormaliseIntoGated)(into, into);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0046c3e0, nfs::math::SettleAlongCubic_46c3e0);
NFS_DIAGNOSTIC_CODE(0x0046c3e0, nfs::math::SettleAlongCubic_46c3e0);
NFS_BIND_CODE(0x00487500, nfs::math::DistanceToSphereExit_487500);
NFS_DIAGNOSTIC_CODE(0x00487500, nfs::math::DistanceToSphereExit_487500);
NFS_BIND_CODE(0x00418860, nfs::math::SideDirection_418860);
NFS_DIAGNOSTIC_CODE(0x00418860, nfs::math::SideDirection_418860);
NFS_BIND_CODE(0x00486ec0, nfs::math::TurnAndCompose_486ec0);
NFS_DIAGNOSTIC_CODE(0x00486ec0, nfs::math::TurnAndCompose_486ec0);
NFS_BIND_CODE(0x0046bdc0, nfs::math::StepCurve_46bdc0);
NFS_DIAGNOSTIC_CODE(0x0046bdc0, nfs::math::StepCurve_46bdc0);
NFS_BIND_CODE(0x00460000, nfs::math::bDistToLine);
NFS_DIAGNOSTIC_CODE(0x00460000, nfs::math::bDistToLine);
NFS_BIND_CODE(0x0045ddf0, nfs::math::ArcTangent_45ddf0);
NFS_DIAGNOSTIC_CODE(0x0045ddf0, nfs::math::ArcTangent_45ddf0);
