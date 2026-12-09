#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/controllers/cameramover.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::math {
float* MultiplyAdd3IntoFirst(float* result, const float* base, const float* direction, float amount);;
using MultiplyAdd3IntoFirstFn = float*(float* result, const float* base, const float* direction, float amount);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double Distance3(const float* a, const float* b);
void CrossIntoFirst(float* result, const float* left, const float* right);
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world



// 0x00470bf0 -- two probes cast alongside a path to see how far something
// juts into it, and a push-away vector built from the worst of the two.
// thiscall, four stack arguments, ret 0x10, and the answer is whether the
// second probe hit anything.
//
// The first argument is never read. The second is the point the path comes
// from, the third the point it goes to, and the fourth a four-float answer.
//
// The delta is from minus to -- it points backwards along the path -- and its
// length is measured once. Shorter than a thousandth and the function gives
// up before it has written anything, answering false. The delta is also kept
// unnormalised, because the two probes are offsets rather than points.
//
// The width of the sweep comes from a count the game keeps as a word at
// +0xC4 of the object at self+0x1C, scaled by a small constant and then held
// between one and one and a half. That weight times the path's length times
// 0.44 is how far to either side the probes are pushed, and the side is the
// direction crossed with straight up -- which for a direction in the plane
// comes out as its perpendicular, (-y, x, 0).
//
// Each probe is then normalised, and the ray it stands for starts nine tenths
// of a unit back from the far end along it. Both ends go into the query in a
// permuted frame -- (x, y, z) laid down as (-y, z, x) -- and what comes back
// is permuted the same way, so the hit point and its normal are read back as
// (a[2], -a[0], a[1]).
//
// What a hit is worth is how much nearer it is than the ray's own start,
// measured from the point the path comes from, times a weight that rises as
// the surface turns away: one plus six tenths of one minus the straightened
// dot of the surface normal with the path. The larger of the two probes' worth
// is what the function carries out.
//
// That value is not handed over as it stands. It is averaged with what the
// object already holds at self+0x64, and the average is both the new value of
// the field and the length of the answer. The original writes the field the
// long way round -- value minus half, plus what was there -- rather than
// storing the half it just computed, and the two are not the same number
// once rounding is in it, so it is written that way here.
//
// A non-positive average leaves the answer as four zeroes: the three slots it
// would otherwise fill were zeroed at the top of the frame and the fourth
// always is.
//
// The answer is the flag of the *second* probe, not of either. The original
// keeps it in the low byte of the register that also holds the third argument
// and reloads that argument at the top of every turn of the loop, which is
// what says the flag is written on every turn and read only at the end.
//
// The numerical path is compared to the original 0x470BF0 in both x87
// precision modes and all rounding directions; runtime scene queries are borrowed.

namespace nfs::math {
namespace {

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }
inline float Narrow(long double value) {
    volatile float result = static_cast<float>(value);
    return result;
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// destination = first cross second.
using CrossFn = void(float* destination, const float* first,
                     const float* second);

// destination = base + direction * scale.
using MultiplyAddFn = float* (float* destination, const float* base,
                           const float* direction, float scale);

// destination = source / |source|, or (1, 0, 0) when the source is nothing.
using NormalizeFn = void(float* destination, const float* source);

// |first - second|, answered on the coprocessor stack and not rounded.
using DistanceFn = long double(const float* first, const float* second);

// The eighty-eight byte block the query fills in.
using MakeResultFn = void* NFS_THISCALL(void* block);

// The query itself: the two ends of the ray, the block to fill, and what to
// let through.
using QueryFn = int NFS_THISCALL(void* filter, const float* segment,
                                 void* result, int mode);

}  // namespace

bool NFS_THISCALL SweepAside_470bf0(void* self, int, const float* from,
                                    const float* to, float* answer) {
    auto* const obj = static_cast<::nfs::camera::CameraMover*>(self);
    float held[3];
    held[0] = 0.0f;
    held[1] = 0.0f;
    held[2] = 0.0f;

    const int rate = At<unsigned short>(obj->field_1c, 0xc4);
    const long double raw = static_cast<long double>(rate) *
                            Global<const float>(NFS_AT(rdata_00894C14));
    const float scaled = Narrow(raw);

    // The comparison is against the unrounded product; every use below is of
    // the rounded one, and the original is written that way.
    float weight;
    if (!(raw > Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))) {
        weight = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    } else if (Global<const float>(NFS_AT(earlySharedFloat1p5)) < scaled) {
        weight = 1.5f;
    } else {
        weight = scaled;
    }

    float delta[3];
    delta[0] = Narrow(Wide(from[0]) - to[0]);
    delta[1] = Narrow(Wide(from[1]) - to[1]);
    const long double deltaZ = static_cast<long double>(from[2]) - to[2];
    delta[2] = Narrow(deltaZ);

    const long double wideLength = __builtin_sqrtl(deltaZ * deltaZ +
                        static_cast<long double>(delta[1]) * delta[1] +
                        static_cast<long double>(delta[0]) * delta[0]);
    const float length = Narrow(wideLength);
    if (wideLength < Global<const float>(NFS_AT(earlySharedFloat0p001))) {
        return false;
    }

    const long double reciprocal = Wide(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) / length;
    const float direction[3] = {
        Narrow(delta[0] * reciprocal),
        Narrow(delta[1] * reciprocal),
        Narrow(deltaZ * reciprocal),
    };

    float upward[3];
    upward[0] = 0.0f;
    upward[1] = 0.0f;
    upward[2] = 1.0f;

    float sideways[3];
    ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(sideways, upward, direction);

    const float reach = Narrow(static_cast<long double>(weight) *
                                           length *
                                           Global<const float>(NFS_AT(rdata_00894C10)));

    // Sixteen bytes apart, as the original walks them, and only three of the
    // four written.
    float probes[2][4];
    ::nfs::Named<::nfs::math::MultiplyAdd3IntoFirstFn>(&::nfs::math::MultiplyAdd3IntoFirst)(probes[0], delta, sideways,
                                              reach);
    ::nfs::Named<::nfs::math::MultiplyAdd3IntoFirstFn>(&::nfs::math::MultiplyAdd3IntoFirst)(probes[1], delta, sideways,
                                              -reach);

    float best = 0.0f;
    bool struck = false;
    for (int turn = 0; turn < 2; ++turn) {
        float along[3];
        ::nfs::Named<NormalizeFn>(&::nfs::math::NormaliseThree)(along, probes[turn]);

        float aimed[3];
        aimed[0] = along[0];
        aimed[1] = along[1];
        aimed[2] = along[2];

        float start[3];
        // 470DF9 passes the stored F32 word, so GCC's i686 excess precision
        // must not re-round a decimal literal under the current x87 mode.
        ::nfs::Named<::nfs::math::MultiplyAdd3IntoFirstFn>(&::nfs::math::MultiplyAdd3IntoFirst)(start, to, aimed,
                                              std::bit_cast<float>(0xbf666666u));

        // Both ends of the ray, each in sixteen bytes and each laid down as
        // (-y, z, x).
        float segment[8];
        segment[0] = -from[1];
        segment[1] = from[2];
        segment[2] = from[0];
        segment[4] = -start[1];
        segment[5] = start[2];
        segment[6] = start[0];

        float result[22];
        ::nfs::Named<MakeResultFn>(&::nfs::world::Construct_4048c0)(result);

        int filter[2];
        filter[0] = 0;
        filter[1] = 3;

        struck = ::nfs::world::WCollisionMgr::CheckSegment(filter, segment, result,
                                                     2) != 0;
        if (!struck) {
            continue;
        }

        // The hit point and the surface normal, read back out of the permuted
        // frame the query answers in.
        float place[3];
        place[1] = -result[0];
        place[0] = result[2];
        place[2] = result[1];

        // FCHS precedes FMUL. Keep the negated operand materialized so the
        // compiler cannot turn the sum into a subtraction of a product;
        // that would round the opposite sign under directed rounding.
        volatile long double negativeNormal = -Wide(result[4]);
        const float leaning = Narrow(
            static_cast<long double>(result[5]) * direction[2] +
            negativeNormal * direction[1] +
            static_cast<long double>(result[6]) * direction[0]);

        const long double span =
            ::nfs::Named<DistanceFn>(&::nfs::math::Distance3)(from, start);
        const float span_kept = Narrow(span);
        const long double depth =
            span_kept - ::nfs::Named<DistanceFn>(&::nfs::math::Distance3)(from, place);

        // 470F03 stores the dot before both distance calls. 470F22 reloads
        // that F32 slot, then FABS removes its sign, including NaNs and -0.
        const long double straight = __builtin_fabsl(static_cast<long double>(leaning));
        const long double worth =
            depth * ((Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) - straight) *
                         Global<const float>(NFS_AT(rdata_008945FC)) +
                     Global<const float>(NFS_AT(sharedUnitAndBaseInterface)));

        if (worth > best) {
            best = Narrow(worth);
        }
    }

    const long double settled =
        (static_cast<long double>(best) + At<float>(self, 0x64)) *
        Global<const float>(NFS_AT(cameraCurveHalfRecord));
    At<float>(self, 0x64) = Narrow(
        static_cast<long double>(best) - settled + At<float>(self, 0x64));

    long double carried;
    if (settled > Global<const float>(NFS_AT(sharedFloatZero))) {
        held[0] = Narrow(direction[0] * settled);
        held[1] = Narrow(direction[1] * settled);
        carried = settled * direction[2];
    } else {
        carried = held[2];
    }

    answer[0] = held[0];
    answer[2] = Narrow(carried);
    answer[1] = held[1];
    answer[3] = 0.0f;
    return struck;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00470bf0, nfs::math::SweepAside_470bf0);
NFS_DIAGNOSTIC_CODE(0x00470bf0, nfs::math::SweepAside_470bf0);
