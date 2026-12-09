#include "game/memory/runtime_memory.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/curves/spline_arc_length_resolutions.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// ---------------------------------------------------------------------------
// 0x00659FF0 -- rebuild a spline's arc-length lookup table. This in ecx,
// nothing on the stack, bare `ret`. Neither caller -- 0x0065A350 nor
// 0x0065A8E0 -- reads eax afterwards (the first loads [esi+0x20], the second
// [edi+0x1c]), so the body is void, which is what it looks like anyway.
//
// The object, read out of this body alone:
//
//     +0x04  how many control points the spline has
//     +0x08  which kind it is: 0 and 2 span points-1, 1 spans points
//     +0x14  cleared on the way out -- the "needs rebuilding" flag
//     +0x18  how many floats the table has room for; doubled until it fits
//     +0x1C  which entry of the resolution table at 0x008F8108 was chosen
//     +0x20  the whole length of the curve
//     +0x28  how many entries were actually written
//     +0x2C  the table itself
//
// The work is in three parts.
//
// First it measures the curve: walk the parameter from 0 in steps of 0.1,
// ask 0x00659DB0 for the point at each step, and add up the distances between
// consecutive points. 0x00659DB0 is the evaluator -- this in ecx, the answer's
// address and the parameter on the stack, `ret 0x8` -- and 0x0045F340 is the
// plain distance between two three-float points.
//
// Second it picks a resolution. The measured length, times 1.4 and times
// 65536, is compared against the room in the table multiplied by each of the
// seven values at 0x008F8108 -- 16, 64, 256, 1024, 4096, 16384, 65536 -- and
// the first that reaches it wins. If none does, the table's size is doubled
// and the whole search runs again. The chosen value over 65536 is the arc
// length one table entry stands for; call it the unit.
//
// Third it walks the curve again, this time in steps of 1/1024 of the
// parameter, and every time the running length passes another whole unit it
// writes down where in the parameter that happened. Entry zero is 0 by
// definition; the last entry is fitted to the far end of the curve after the
// walk.
//
// Two things in that walk are transcribed as they stand rather than tidied:
//
//   * the interpolation inside a step divides by the unit, not by the length
//     of the step it is interpolating across. The closing fit at the end of
//     the body does it the other way -- it divides the leftover parameter by
//     the leftover length -- so the two are not the same calculation, and the
//     bytes at 0x0065A24A are `d8 f1`, `fdiv st,st(1)` with the unit in st(1),
//     read off the image rather than from the listing to be sure of the
//     operand order;
//   * the middle walk is entered past a test of `(float)(i+1) < (float)i`,
//     which no pair of consecutive integers satisfies until they stop being
//     distinct as floats. It is the hoisted first test of the walk's own
//     condition, and it stays here for that reason.
//
// The frame keeps the running parameter and the outer counter in slots it
// reads back both ways -- an int for the evaluator's argument and a float for
// the arithmetic -- which is what MSVC does when a float argument is pushed as
// a word. Here that is two variables, an int and a float, which is the same
// thing said in a language that has types.
//
// Precision follows the project's rule: what the original keeps on the
// register stack is `long double` here, and what it spills as a DWORD is
// `float`. It matters in three places -- the parameter, the running length,
// and the threshold -- because each is compared while still in a register
// after having been stored rounded, and the two values differ in the last
// bits.
// ---------------------------------------------------------------------------

namespace nfs::math {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}


// 0x00659DB0 -- the point on the curve at one parameter. This in ecx, the
// answer's address and the parameter on the stack, `ret 0x8`.
using EvalFn = void NFS_THISCALL(void* self, float* answer, float at);

// 0x0045F340 -- the distance between two points of three floats. Cdecl, bare
// `ret`, answers in st0.
using DistanceFn = float(const float* from, const float* to);

// 0x007C66D0 takes a block, 0x007C7250 gives one back. Both cdecl.
using AllocFn = void*(unsigned size);
using FreeFn = int (void* block);

constexpr unsigned kPointCountAt = 0x4u;
constexpr unsigned kKindAt = 0x8u;
constexpr unsigned kDirtyAt = 0x14u;
constexpr unsigned kRoomAt = 0x18u;
constexpr unsigned kClassAt = 0x1cu;
constexpr unsigned kLengthAt = 0x20u;
constexpr unsigned kWrittenAt = 0x28u;
constexpr unsigned kTableAt = 0x2cu;

// The step the first walk takes, and the step the second one takes.
constexpr float kCoarseStep = 0.1f;
constexpr float kFineStep = 0.0009765625f;  // 1/1024

// The length is scaled by these before it is compared against the resolution
// table, and each entry of that table is divided by 65536 to become a unit.
constexpr float kLengthMargin = 1.4f;
constexpr float kScale = 65536.0f;
constexpr float kInvScale = 0.0000152587890625f;  // 1/65536

constexpr int kClassCount = static_cast<int>(kSplineArcLengthResolutions.size());

float ScaledUnitLength(int resolutionClass) {
    return kSplineArcLengthResolutions[resolutionClass].scaledUnitLength;
}

// How far the parameter runs, which the kind at +0x08 decides. Anything but
// the three known kinds spans nothing.
float SpanOf(void* self) {
    switch (At<int>(self, kKindAt)) {
        case 0:
        case 2:
            return static_cast<float>(At<int>(self, kPointCountAt) - 1);
        case 1:
            return static_cast<float>(At<int>(self, kPointCountAt));
        default:
            return 0.0f;
    }
}

// The evaluator's answer is three floats, but the original keeps sixteen bytes
// for each of the two it holds -- the frame slots are 0x10 apart -- and copies
// twelve. Sixteen here for the same reason: what 0x00659DB0 hands on to
// 0x00659CE0 and from there to 0x0045F640 is not read in this body, and a
// buffer that is too small is the one mistake nothing downstream would catch.
constexpr unsigned kPointRoom = 4u;

void CopyPoint(float* to, const float* from) {
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
}

}  // namespace

void NFS_THISCALL BuildArcLengthTable_659ff0(void* self) {
    EvalFn* const evaluate = ::nfs::CodeAt<EvalFn>(0x00659db0u);
    DistanceFn* const distance = ::nfs::CodeAt<DistanceFn>(0x0045f340u);

    const float span = SpanOf(self);

    // ---- how long the curve is, walked in steps of a tenth ----------------
    float previous[kPointRoom];
    float current[kPointRoom];
    float total = 0.0f;

    evaluate(self, previous, 0.0f);
    if (kCoarseStep <= span) {
        float at = kCoarseStep;
        for (;;) {
            evaluate(self, current, at);
            total = total + distance(previous, current);
            CopyPoint(previous, current);
            // The sum stays on the register stack for the test and is only
            // rounded on its way into the slot.
            const long double advanced =
                static_cast<long double>(at) + kCoarseStep;
            at = static_cast<float>(advanced);
            if (!(advanced <= span)) {
                break;
            }
        }
    }

    // ---- which resolution the table can hold ------------------------------
    const long double wanted =
        static_cast<long double>(total) * kLengthMargin * kScale;
    for (;;) {
        const int room = At<int>(self, kRoomAt);
        const float roomAsFloat = static_cast<float>(room);
        int found = 0;
        while (found < kClassCount) {
            if (static_cast<long double>(roomAsFloat) * ScaledUnitLength(found) >=
                wanted) {
                At<int>(self, kClassAt) = found;
                break;
            }
            ++found;
        }
        if (found == kClassCount) {
            At<int>(self, kRoomAt) = room + room;
            continue;
        }
        break;
    }

    // ---- room for the table ----------------------------------------------
    void* const stale = At<void*>(self, kTableAt);
    if (stale != nullptr) {
        ::nfs::memory::runtime::Release(stale);
    }
    float* const table = static_cast<float*>(
        ::nfs::memory::runtime::Allocate(At<unsigned>(self, kRoomAt) * 4u));
    ::nfs::StoreWord(self, kTableAt, static_cast<void*>(table));

    // One entry of the table stands for this much arc length.
    float thresholdSlot = static_cast<float>(
        static_cast<long double>(ScaledUnitLength(At<int>(self, kClassAt))) * kInvScale);

    table[0] = 0.0f;
    evaluate(self, previous, 0.0f);

    float accumulated = 0.0f;
    float atLastStep = 0.0f;
    int written = 1;
    long double threshold = thresholdSlot;

    // The parameter of the far end, brought down to a whole number the way the
    // original does it: truncate through the CRT, then take one off if the
    // truncation went the wrong way, which for a negative span it does.
    const float truncated =
        static_cast<float>(::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(span)));

    int whole = 0;
    for (;;) {
        long double bound = truncated;
        if (bound > span) {
            bound = bound - 1.0f;
        }

        const float wholeAsFloat = static_cast<float>(whole);
        if (!(wholeAsFloat <= bound)) {
            break;
        }

        const int nextWhole = whole + 1;
        const float limit = static_cast<float>(nextWhole);
        float at = wholeAsFloat;
        // The hoisted first test of the walk below. No two consecutive
        // integers satisfy it while they are still distinct as floats.
        if (limit < at) {
            whole = nextWhole;
            continue;
        }

        for (;;) {
            evaluate(self, current, at);
            accumulated = accumulated + distance(previous, current);

            threshold = thresholdSlot;
            if (threshold <= accumulated) {
                // The parameter this step started from, which is what the
                // entries written here are measured out of.
                const float base =
                    static_cast<float>(static_cast<long double>(at) - kFineStep);
                for (;;) {
                    float* const into = At<float*>(self, kTableAt);
                    long double unit =
                        static_cast<long double>(
                            ScaledUnitLength(At<int>(self, kClassAt))) *
                        kInvScale;
                    ++written;
                    into[written - 1] = static_cast<float>(
                        ((threshold - atLastStep) / unit) * kFineStep + base);
                    unit = static_cast<long double>(
                               ScaledUnitLength(At<int>(self, kClassAt))) *
                           kInvScale;
                    threshold = threshold + unit;
                    if (!(threshold < accumulated)) {
                        break;
                    }
                }
                thresholdSlot = static_cast<float>(threshold);
            }

            const long double advanced =
                static_cast<long double>(at) + kFineStep;
            at = static_cast<float>(advanced);
            CopyPoint(previous, current);
            atLastStep = accumulated;
            if (!(advanced <= limit)) {
                break;
            }
        }

        whole = nextWhole;
    }

    // ---- the last entry, fitted to the far end ----------------------------
    const float end = SpanOf(self);
    float* const into = At<float*>(self, kTableAt);
    const int chosen = At<int>(self, kClassAt);
    const long double unit =
        static_cast<long double>(ScaledUnitLength(chosen)) * kInvScale;
    const long double reach =
        (static_cast<long double>(end) - into[written - 1]) * ScaledUnitLength(chosen) *
        kInvScale;
    const long double left =
        static_cast<long double>(accumulated) - (threshold - unit);
    const int slot = written;
    ++written;
    into[slot] = static_cast<float>(reach / left + into[slot - 1]);

    At<int>(self, kWrittenAt) = written;
    At<float>(self, kLengthAt) = accumulated;
    At<int>(self, kDirtyAt) = 0;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00659ff0, nfs::math::BuildArcLengthTable_659ff0);
NFS_DIAGNOSTIC_CODE(0x00659ff0, nfs::math::BuildArcLengthTable_659ff0);
