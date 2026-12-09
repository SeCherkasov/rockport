#if defined(__x86_64__)
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/legacy/rawmath.h"
namespace nfs::math { Calculation UMath_Normalize(float*); void ClosestPointOnSegmentXZ(const float*,const void*,float*); }
namespace nfs::math {
namespace {

// 0x0041A230 -- the fraction of the step at which two points close on each
// other, or zero when they are not closing at all. Four flattened points.
using ApproachFn = float(const float* first, const float* second,
                         const float* third, const float* fourth);
// 0x007675C0 -- the point on an infinite line nearest a given point. The line
// arrives as two four-wide ends laid out one after the other; the answer is
// three wide and its middle component is set to zero.
using NearestOnLineFn = void(const float* point, const float* line,
                             float* answer);
// 0x005C5E80 -- `fld; fsqrt; ret`. The answer is never rounded to memory, so
// it is taken as a Calculation: that is what the original compares.
using SquareRootFn = Calculation(float value);

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline Calculation Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes.
inline float Narrow(Calculation value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// A word the original carries in a general register: the four bytes as they
// stand, whatever they mean.
inline void MoveWord(float* to, const float* from) {
    __builtin_memcpy(to, from, sizeof *to);
}

inline void PutWord(float* to, unsigned bits) {
    __builtin_memcpy(to, &bits, sizeof *to);
}

// The flattening: lead and along carried word for word, height set to the
// literal nought the original writes (0x0041A32A and its three fellows).
inline void Flatten(float* flat, const float* point) {
    MoveWord(flat + 0, point + 0);
    PutWord(flat + 1, 0u);
    MoveWord(flat + 2, point + 2);
}

}  // namespace

namespace {
Calculation ApproachRatio(const float* from, const float* point,
                          const float* to, const float* origin) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        float direction[3];
        for (unsigned axis=0;axis<3;++axis) {
            volatile float difference=static_cast<Real>(to[axis])-from[axis];
            direction[axis]=difference;
        }
        const Real length=UMath_Normalize(direction);
        volatile float lengthSlot=static_cast<float>(length);
        if (length <= 0.0f) return 0.0f;
        const Real dx=static_cast<Real>(point[0])-origin[0];
        const Real dy=static_cast<Real>(point[1])-origin[1];
        const Real dz=static_cast<Real>(point[2])-origin[2];
        const Real dot=(dx*direction[0]+dz*direction[2])+dy*direction[1];
        if (dot <= 0.0f) return 0.0f;
        return static_cast<Real>(lengthSlot)/dot;
    });
}
}
// 0x0041A2C0. Six arguments on the stack, none of them taken off by the body.
float CirclesMeetOnGround_41a2c0(const float* first_start,
                                 const float* first_end, float first_radius,
                                 const float* second_start,
                                 const float* second_end,
                                 float second_radius) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> float {
        [[maybe_unused]] auto Wide = [](float value) -> Real { return static_cast<Real>(value); };

        float flat_first_start[3];
        float flat_second_end[3];
        float flat_first_end[3];
        float flat_second_start[3];
        Flatten(flat_first_start, first_start);
        Flatten(flat_second_end, second_end);
        Flatten(flat_first_end, first_end);
        Flatten(flat_second_start, second_start);

        // `fstp [esp+0x10]` at 0x0041A34F: the answer of the helper is put down
        // narrow, and every reader below -- the test, the two lines and the answer
        // itself -- reads that word back.
        const float fraction = Narrow(ApproachRatio(
            flat_first_start, flat_first_end, flat_second_start, flat_second_end));

        // The zero left on the register stack by 0x0041A353 is the one at
        // 0x00890968, and it is what the function answers with here and below.
        const float zero = 0.0f;
        if (fraction <= zero) {
            return zero;
        }

        // Where the first circle would be at that fraction, expressed as a line
        // from where it starts. The height stays zero, and it is written as the
        // fraction times zero because that is what the original multiplies -- the
        // zero it left on the register stack after the comparison above.
        float point[4];
        MoveWord(point + 0, flat_second_start + 0);
        point[1] = zero;
        MoveWord(point + 2, flat_second_start + 2);
        PutWord(point + 3, 0x3f800000u);

        float line[8];
        MoveWord(line + 0, flat_first_start + 0);
        line[1] = zero;
        MoveWord(line + 2, flat_first_start + 2);
        PutWord(line + 3, 0x3f800000u);
        // `fstp [esp+0x68]`, `[esp+0x6c]` and `[esp+0x70]` at 0x0041A3B9,
        // 0x0041A3D6 and 0x0041A3FD: the three the original works out, all narrow.
        line[4] = Narrow((flat_first_end[0] - Wide(flat_second_end[0])) * fraction +
                         flat_first_start[0]);
        line[5] = Narrow(fraction * Wide(zero));
        line[6] = Narrow((flat_first_end[2] - Wide(flat_second_end[2])) * fraction +
                         flat_first_start[2]);
        // line[7] is never written: 0x007675C0 does not read it.

        float nearest[3];
        ClosestPointOnSegmentXZ(point, line, nearest);

        const Real across = point[0] - Wide(nearest[0]);
        const Real along = point[2] - Wide(nearest[2]);
        // `fstp [esp+0x50]` at 0x0041A43D, and the word is what goes on the stack
        // for the square root at 0x0041A447.
        const float squared = Narrow(along * along + across * across);
        const Real gap = ::nfs::math::SquareRootRaw(squared);

        // `fcompp` at 0x0041A460 under mask 0x5 with `jp`: only an ordered "less"
        // falls through to the nought, so a gap that does not compare answers with
        // the fraction.
        if (first_radius + Wide(second_radius) < gap) {
            return zero;
        }
        return fraction;
    });
}

}  // namespace nfs::math
#else
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x0041A2C0 -- do two circles moving along the ground meet? The answer is the
// fraction of the step at which they first could, or zero for "they do not".
//
// Everything is done flat: each point that comes in is copied with its height
// replaced by zero before it is used, and the answer never looks at height
// again.
//
// Every one of those copies is a `mov` -- eight of them between 0x0041A2CD and
// 0x0041A30B, and eight more building the point and the line below. Not one
// value the original merely carries goes through the register stack, so the
// copies are written here as word moves: that is the transcription, and it
// costs nothing.
//
// It is worth saying what that fidelity is and is not worth here. Elsewhere a
// word move keeps a signalling not-a-number signalling where a load would
// quieten it; through this function it cannot be told apart from a load,
// because nothing the original merely carries reaches the answer. The answer
// is the helper's fraction or the nought, and any arithmetic on the way turns
// either kind of not-a-number into the same quiet one. The stand agrees: with
// the word moves written as plain assignments it converges on all 587 runs,
// signalling values in every one of the sixteen cells included. So the moves
// stand on the disassembly, not on the stand.
//
// The four values the original works out are another matter: each is stored
// narrow, and the slot says so. Those the stand does not fault either, and for
// a duller reason -- the fraction arrives already narrow because the helper's
// answer is a float, and the three fields of the line are only ever read by
// 0x007675C0, which cannot see a wider copy. What the stand does hold are the
// two guards: written with a negation instead of the plain comparison they
// give 52 and 60 mismatches, both from the not-a-number rows.

namespace nfs::math {
namespace {

// 0x0041A230 -- the fraction of the step at which two points close on each
// other, or zero when they are not closing at all. Four flattened points.
using ApproachFn = float(const float* first, const float* second,
                         const float* third, const float* fourth);
// 0x007675C0 -- the point on an infinite line nearest a given point. The line
// arrives as two four-wide ends laid out one after the other; the answer is
// three wide and its middle component is set to zero.
using NearestOnLineFn = void(const float* point, const float* line,
                             float* answer);
// 0x005C5E80 -- `fld; fsqrt; ret`. The answer is never rounded to memory, so
// it is taken as a long double: that is what the original compares.
using SquareRootFn = long double(float value);

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// A word the original carries in a general register: the four bytes as they
// stand, whatever they mean.
inline void MoveWord(float* to, const float* from) {
    __builtin_memcpy(to, from, sizeof *to);
}

inline void PutWord(float* to, unsigned bits) {
    __builtin_memcpy(to, &bits, sizeof *to);
}

// The flattening: lead and along carried word for word, height set to the
// literal nought the original writes (0x0041A32A and its three fellows).
inline void Flatten(float* flat, const float* point) {
    MoveWord(flat + 0, point + 0);
    PutWord(flat + 1, 0u);
    MoveWord(flat + 2, point + 2);
}

}  // namespace

// 0x0041A2C0. Six arguments on the stack, none of them taken off by the body.
float CirclesMeetOnGround_41a2c0(const float* first_start,
                                 const float* first_end, float first_radius,
                                 const float* second_start,
                                 const float* second_end,
                                 float second_radius) {
    float flat_first_start[3];
    float flat_second_end[3];
    float flat_first_end[3];
    float flat_second_start[3];
    Flatten(flat_first_start, first_start);
    Flatten(flat_second_end, second_end);
    Flatten(flat_first_end, first_end);
    Flatten(flat_second_start, second_start);

    // `fstp [esp+0x10]` at 0x0041A34F: the answer of the helper is put down
    // narrow, and every reader below -- the test, the two lines and the answer
    // itself -- reads that word back.
    const float fraction = Narrow(::nfs::CodeAt<ApproachFn>(0x0041a230u)(
        flat_first_start, flat_first_end, flat_second_start, flat_second_end));

    // The zero left on the register stack by 0x0041A353 is the one at
    // 0x00890968, and it is what the function answers with here and below.
    const float zero = Constant(NFS_AT_INT(sharedFloatZero));
    if (fraction <= zero) {
        return zero;
    }

    // Where the first circle would be at that fraction, expressed as a line
    // from where it starts. The height stays zero, and it is written as the
    // fraction times zero because that is what the original multiplies -- the
    // zero it left on the register stack after the comparison above.
    float point[4];
    MoveWord(point + 0, flat_second_start + 0);
    point[1] = zero;
    MoveWord(point + 2, flat_second_start + 2);
    PutWord(point + 3, 0x3f800000u);

    float line[8];
    MoveWord(line + 0, flat_first_start + 0);
    line[1] = zero;
    MoveWord(line + 2, flat_first_start + 2);
    PutWord(line + 3, 0x3f800000u);
    // `fstp [esp+0x68]`, `[esp+0x6c]` and `[esp+0x70]` at 0x0041A3B9,
    // 0x0041A3D6 and 0x0041A3FD: the three the original works out, all narrow.
    line[4] = Narrow((flat_first_end[0] - Wide(flat_second_end[0])) * fraction +
                     flat_first_start[0]);
    line[5] = Narrow(fraction * Wide(zero));
    line[6] = Narrow((flat_first_end[2] - Wide(flat_second_end[2])) * fraction +
                     flat_first_start[2]);
    // line[7] is never written: 0x007675C0 does not read it.

    float nearest[3];
    CodeAt<NearestOnLineFn>(0x007675c0u)(point, line, nearest);

    const long double across = point[0] - Wide(nearest[0]);
    const long double along = point[2] - Wide(nearest[2]);
    // `fstp [esp+0x50]` at 0x0041A43D, and the word is what goes on the stack
    // for the square root at 0x0041A447.
    const float squared = Narrow(along * along + across * across);
    const long double gap = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);

    // `fcompp` at 0x0041A460 under mask 0x5 with `jp`: only an ordered "less"
    // falls through to the nought, so a gap that does not compare answers with
    // the fraction.
    if (first_radius + Wide(second_radius) < gap) {
        return zero;
    }
    return fraction;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0041a2c0, nfs::math::CirclesMeetOnGround_41a2c0);
NFS_DIAGNOSTIC_CODE(0x0041a2c0, nfs::math::CirclesMeetOnGround_41a2c0);

#endif
