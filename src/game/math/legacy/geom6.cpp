#include "game/math/geometry/legacy_geometry.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/render/lighting/xbox360_environment.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/attrib/collections/shared_surface_storage.h"
#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/attrib/render/ivisualtreatment.h"
#include "game/frontend/map/worldmap.h"
#include "game/race/legacy/gracestatus.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/render/original_data/objects.h"
#include "game/render/scene/frustum.h"

// The last slice of the ninety-one to one-hundred-and-sixty band. Three
// things in here are worth saying out loud before they read as mistakes.
//
// The transform at 0x005c6340 counts down through an argument without ever
// advancing either of its pointers, so every round writes the same three
// words from the same three words. The loop is kept because it is what the
// original does and a caller may be relying on nothing more than that it
// returns.
//
// The slope at 0x0046bc80 divides one by a field and then multiplies the
// quotient back by the same field. The product is not quite one and the code
// uses it as a factor, so it stays.
//
// The pair test at 0x00626f10 compares its mode against one and then never
// branches on the answer — both arms use the same half. The comparison is
// dropped here rather than transcribed, because there is nothing for it to
// do.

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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

inline float Absolute(float value) {
    float result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

// The angle whose tangent is the first over the second, quadrant and all.
// fpatan takes them the other way round from the name, so the operands are
// given in the order the instruction wants.
inline float ArcTangent(float opposite, float adjacent) {
    float result;
    __asm__("fpatan" : "=t"(result) : "0"(adjacent), "u"(opposite) : "st(1)");
    return result;
}

}  // namespace

// Three unsigned bytes opened out through a block that carries an origin and
// a scale for each. The first byte is halved before anything else happens to
// it and uses a different constant from the other two.


// A raw axis reading brought into a range through a cubic whose bend the
// second argument sets: no bend at all leaves the response straight, and the
// full amount pushes it out to the cube. The range is given as its two ends
// and used as a half-width and a centre, both halved toward nought.


// Three copies of one point laid out sixteen bytes apart, with the first
// component nudged in the second copy and the third in the last — the corner
// and the two neighbours a difference needs.
void NFS_THISCALL OpenSpanRecord(void* self, const float* point) {
    At<unsigned>(self, 0x00) = At<unsigned>(point, 0x00);
    At<float>(self, 0x10) = point[0] + Constant(NFS_AT_INT(sharedFloat0p2));
    At<unsigned>(self, 0x20) = At<unsigned>(point, 0x00);

    At<float>(self, 0x04) = point[1];
    At<float>(self, 0x14) = point[1];
    At<float>(self, 0x24) = point[1];

    At<unsigned>(self, 0x08) = At<unsigned>(point, 0x08);
    At<unsigned>(self, 0x18) = At<unsigned>(point, 0x08);
    At<float>(self, 0x28) = point[2] + Constant(NFS_AT_INT(sharedFloat0p2));

    At<unsigned short>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) |= 1;
    At<unsigned>(self, 0x38) = Global<unsigned>(::nfs::attrib::SharedSurfaceCollectionAddress());
}

// A point through a full affine transform. The second and third components
// are worked out before the first, which is why the answers are written back
// out of order.
//
// This is the body. The address the game jumps to is the thunk below it, and
// the reason for that is written there.
void ApplyTransformToPointBody(float* result, const void* matrix,
                               const float* point) {
    const float second = At<float>(matrix, 0x24) * point[2] +
                         At<float>(matrix, 0x04) * point[0] +
                         At<float>(matrix, 0x14) * point[1] +
                         At<float>(matrix, 0x34);
    const float third = At<float>(matrix, 0x28) * point[2] +
                        At<float>(matrix, 0x08) * point[0] +
                        At<float>(matrix, 0x18) * point[1] +
                        At<float>(matrix, 0x38);
    const float first = At<float>(matrix, 0x20) * point[2] +
                        At<float>(matrix, 0x10) * point[1] +
                        At<float>(matrix, 0x00) * point[0] +
                        At<float>(matrix, 0x30);

    result[0] = first;
    result[1] = second;
    result[2] = third;
}

// The thunk. This is the one the whole check was built out of.
//
// The original touches eax and ecx and nothing else: it never writes edx. MSVC
// could see that, and let two of the three callers carry a live pointer through
// the call in it. 0x005b7690 holds `this` there and appends to the draw list at
// [edx+0x10c] the instant the call returns; 0x005bb9c0 reads six fields off it.
// Our own body wants a third register for its three pointers and takes edx.
//
// What followed was not a crash: the appends landed on a stack address, the
// draw list stayed empty, and the game ran on with sound, with input, and with
// nothing on the screen. See core/preserve.h.
NFS_KEEP_EDX_CDECL(3, ApplyTransformToPoint,
                   (float*, const void*, const float*),
                   ApplyTransformToPointBody)

// The same timed entry as the one that takes three flag bytes, reached
// through a field of the object rather than being the object, and with the
// flags fixed rather than passed.
void NFS_THISCALL ArmDefaultTimedEvent(void* self, float duration) {
    auto* const visual_treatment = static_cast<::nfs::attrib::IVisualTreatment*>(self);
    void* const entry = visual_treatment->field_1cc;

    float value = duration;
    if (value == Constant(NFS_AT_INT(sharedFloatZero))) {
        const auto& effect = *At<const attrib::CollectionHandle*>(entry, 0);
        value = *render::xbox360_environment::ReadVisualEffectFieldAtOffset(effect, 0x44);
        if (value == Constant(NFS_AT_INT(sharedFloatZero))) {
            return;
        }
    }

    At<char>(entry, 0x0c) = 0;
    At<char>(entry, 0x0d) = 0;
    At<char>(entry, 0x0e) = 1;
    At<float>(entry, 0x04) =
        static_cast<float>(NFS_OBJ(publishedWallClockTicks)) * Constant(NFS_AT_INT(sharedQuarterMillisecond));
    At<float>(entry, 0x08) = value;
}

// How far along a segment a point projects, as a fraction of the segment's
// own length. Not held to the segment's ends: a point beyond either end
// answers outside nought and one.


// Two components brought to a length of one. At exactly nought the answer is
// the first axis.
//
// The root is rounded to a float before anything is asked of it: `fstp DWORD
// PTR [esp+0x8]` at 0x0045f3d9 parks it, the test at 0x0045f3e3 reloads it and
// the divide at 0x0045f3fd takes it from the same slot. A named float does not
// round at -O3 — the value would stay in the coprocessor at full width and the
// reciprocal would come out an ulp away — so the round is forced.


// The slope of the object's own quadratic at the far end, written into the
// object only when it comes out steeper than the argument allows — and then
// written as the argument's own steepness with the original's sign, not as
// the slope itself.
void NFS_THISCALL PublishSlopeIfSteep([[maybe_unused]] void* self,
                                    [[maybe_unused]] float limit) {
    // Preserve the original x87 graph, true formal words and status gates.
    asm volatile(
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fdivs 0x24(%%ecx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x24(%%ecx)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x10(%%ecx)\n\t"
        "fmuls " NFS_ASM_AT(rdata_008945E6, +0x6, 0x008945ec) "\n\t"
        "flds 0x14(%%ecx)\n\t"
        "fadd %%st(0), %%st(0)\n\t"
        "faddp %%st(0), %%st(1)\n\t"
        "fmul %%st(1), %%st(0)\n\t"
        "fadds 0x18(%%ecx)\n\t"
        "fmulp %%st(0), %%st(2)\n\t"
        "fstp %%st(0)\n\t"
        "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fld %%st(0)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .LPublishSlopeIfSteep_46bcba_%=\n\t"
        "fchs\n\t"
        ".LPublishSlopeIfSteep_46bcba_%=:\n\t"
        "fcoms 0x4(%%esp)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .LPublishSlopeIfSteep_46bcd6_%=\n\t"
        "fdiv %%st(1), %%st(0)\n\t"
        "fmuls 0x4(%%esp)\n\t"
        "fmuls 0x24(%%ecx)\n\t"
        "fstps 0xc(%%ecx)\n\t"
        "fstp %%st(0)\n\t"
        "ret $0x4\n\t"
        ".LPublishSlopeIfSteep_46bcd6_%=:\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "ret $0x4\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                  "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The angle between two vectors, taken from the length of their cross and
// their dot rather than from the dot alone, so it stays accurate all the way
// out to a half turn.


// A point brought out of the camera's own frame and into the object's, both
// components in place. The second is measured from the far edge inward,
// which is where the added one comes from.


// One point through a three-by-three, done over as many times as the count
// asks. Neither pointer moves, so every round is the same round; the loop is
// the original's and is kept.


// The other end of the pair the object watches: the second value up at its
// ceiling and the first still below the middle. Mode two wants them exactly
// one and nought instead.
bool NFS_THISCALL PairHasReachedStarts(const void* self) {
    if (At<int>(self, 0x00) == 2) {
        return *At<const float*>(self, 0x0c) == Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) &&
               *At<const float*>(self, 0x08) == Constant(NFS_AT_INT(sharedFloatZero));
    }

    if (!(*At<const float*>(self, 0x0c) >= Constant(NFS_AT_INT(sharedGeneralHalf)))) {
        return false;
    }
    return *At<const float*>(self, 0x08) < Constant(NFS_AT_INT(sharedGeneralHalf));
}

// Four components agreeing to within a tolerance. A NaN in any difference
// counts as agreement, which is what the original's tests do.


// The stick's own reading brought to the range one either side of nought and
// written into the object. A NaN comes out as the low end.
void NFS_THISCALL PublishClampedStickAxis(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->ReadCatchUpInput();
}

// A sphere on the inside of all six planes the object carries. The radius is
// added to each distance, so a sphere straddling a plane still counts as
// inside it.


// A comparator over two handles: by the first component ascending, and where
// those tie, by the second descending. A NaN anywhere makes the pair equal.
int CompareByFirstThenSecond(const float* const* first,
                             const float* const* second) {
    const float* const left = *first;
    const float* const right = *second;

    const float leading = left[0] - right[0];
    if (leading > Constant(NFS_AT_INT(sharedFloatZero))) {
        return 1;
    }
    if (leading < Constant(NFS_AT_INT(sharedFloatZero))) {
        return -1;
    }

    const float trailing = right[1] - left[1];
    if (trailing > Constant(NFS_AT_INT(sharedFloatZero))) {
        return 1;
    }
    if (trailing < Constant(NFS_AT_INT(sharedFloatZero))) {
        return -1;
    }
    return 0;
}

void NFS_THISCALL MapPointIntoViewport(void* self, float* point) {
    auto* const worldmap = static_cast<::nfs::frontend::WorldMap*>(self);
    const void* const frame = worldmap->field_13c;
    point[0] = (point[0] - At<float>(frame, 0xac)) / At<float>(frame, 0xb4);

    const void* const again = worldmap->field_13c;
    point[1] = (At<float>(again, 0xb0) - point[1]) / At<float>(again, 0xb4) +
               Constant(NFS_AT_INT(sharedUnitAndBaseInterface));

    point[0] = worldmap->field_14c * point[0] + worldmap->field_144;
    point[1] = worldmap->field_150 * point[1] + worldmap->field_148;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004949a0, nfs::math::UnpackBytesThroughBlock);
NFS_DIAGNOSTIC_CODE(0x004949a0, nfs::math::UnpackBytesThroughBlock);
NFS_BIND_CODE(0x006c9f20, nfs::math::ShapeAxisIntoRange);
NFS_DIAGNOSTIC_CODE(0x006c9f20, nfs::math::ShapeAxisIntoRange);
NFS_BIND_CODE(0x007681a0, nfs::math::OpenSpanRecord);
NFS_DIAGNOSTIC_CODE(0x007681a0, nfs::math::OpenSpanRecord);
NFS_BIND_CODE(0x005b0080, nfs::math::ApplyTransformToPoint);
NFS_DIAGNOSTIC_CODE(0x005b0080, nfs::math::ApplyTransformToPoint);
NFS_BIND_CODE(0x0073def0, nfs::math::ArmDefaultTimedEvent);
NFS_DIAGNOSTIC_CODE(0x0073def0, nfs::math::ArmDefaultTimedEvent);
NFS_BIND_CODE(0x00767a20, nfs::math::ProjectionFractionOnSegment);
NFS_DIAGNOSTIC_CODE(0x00767a20, nfs::math::ProjectionFractionOnSegment);
NFS_BIND_CODE(0x0045f3c0, nfs::math::NormalisePlanar);
NFS_DIAGNOSTIC_CODE(0x0045f3c0, nfs::math::NormalisePlanar);
NFS_BIND_CODE(0x0046bc80, nfs::math::PublishSlopeIfSteep);
NFS_DIAGNOSTIC_CODE(0x0046bc80, nfs::math::PublishSlopeIfSteep);
NFS_BIND_CODE(0x0048da30, nfs::math::AngleBetweenVectors);
NFS_DIAGNOSTIC_CODE(0x0048da30, nfs::math::AngleBetweenVectors);
NFS_BIND_CODE(0x00511d90, nfs::math::MapPointIntoViewport);
NFS_DIAGNOSTIC_CODE(0x00511d90, nfs::math::MapPointIntoViewport);
NFS_BIND_CODE(0x005c6340, nfs::math::RotateThroughSquareMatrix);
NFS_DIAGNOSTIC_CODE(0x005c6340, nfs::math::RotateThroughSquareMatrix);
NFS_BIND_CODE(0x00626f10, nfs::math::PairHasReachedStarts);
NFS_DIAGNOSTIC_CODE(0x00626f10, nfs::math::PairHasReachedStarts);
NFS_BIND_CODE(0x0045f760, nfs::math::FourComponentsWithinTolerance);
NFS_DIAGNOSTIC_CODE(0x0045f760, nfs::math::FourComponentsWithinTolerance);
NFS_BIND_CODE(0x005dc1a0, nfs::math::PublishClampedStickAxis);
NFS_DIAGNOSTIC_CODE(0x005dc1a0, nfs::math::PublishClampedStickAxis);
NFS_BIND_CODE(0x006c9510, nfs::math::PointInsideSixPlanes);
NFS_DIAGNOSTIC_CODE(0x006c9510, nfs::math::PointInsideSixPlanes);
NFS_BIND_CODE(0x00738560, nfs::math::CompareByFirstThenSecond);
NFS_DIAGNOSTIC_CODE(0x00738560, nfs::math::CompareByFirstThenSecond);
