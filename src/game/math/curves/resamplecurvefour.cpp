#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#if defined(__x86_64__)
#define NFS_CURVE_ALLOCATE std::malloc
#define NFS_CURVE_RELEASE std::free
#else
#define NFS_CURVE_ALLOCATE ::nfs::memory::runtime::Allocate
#define NFS_CURVE_RELEASE ::nfs::memory::runtime::Release
#endif
#if defined(__x86_64__)
#include <cstdlib>
#endif
#include "game/math/curves/native_curve_paths.h"
#include "game/math/vectors/vector_arithmetic.h"
#if defined(__x86_64__)
#define NFS_CURVE_STORE ::nfs::math::EvaluateNativeSpline
#else
#define NFS_CURVE_STORE ::nfs::CodeAt<StoreSampleFn>(0x006497b0u)
#endif
#if defined(__x86_64__)
#define NFS_CURVE_SAMPLE ::nfs::math::InterpolateKeyedTable
#else
#define NFS_CURVE_SAMPLE ::nfs::CodeAt<SampleFn>(0x00653790u)
#endif
#if defined(__x86_64__)
#include "game/math/geometry/legacy_geometry.h"
#endif
#include "game/math/curves/spline_runtime_layout.h"
#if defined(__x86_64__)
#define NFS_CURVE_kOne kOneValue
#else
#define NFS_CURVE_kOne Global<const float>(NFS_LOCATION_ADDRESS(kOne))
#endif
#include <cstdint>
#include "game/math/calculation.h"
#include "game/memory/runtime_memory.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL MeasureSpline_658300(void* self, int steps);
}  // namespace nfs::math



// ResampleCurveFourTimes, zMisc.obj.

namespace nfs::math {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + ::nfs::math::QuickSplineField(offset));
}

template <class T>
T& Global(std::uintptr_t address) {
    return *reinterpret_cast<T*>(address);
}

// The scratch the pass builds: one entry per point, the sampled field first
// and the point's own ordinal after it. The original writes the field with a
// word move and reads it back with `fld`, so the copy here goes through
// memcpy -- the bits are the same and no load may be hoisted over it.
struct Knot {
    float value;
    float index;
};

// What 0x00653790 is called on: the run of knots and how many there are. The
// original keeps the pair in two adjacent stack words and hands their address
// over as `this`.
struct Curve {
    const Knot* knots;
    int count;
};

// The record the object keeps per point: sixteen bytes, with the field this
// pass works on at +0x0C.
constexpr unsigned kRecordSize = 0x10u;
constexpr unsigned kFieldAt = 0xcu;

// The object's own fields: the mode at +0x04, the record array at +0x24, the
// count at +0x1E as a sixteen-bit number.
constexpr unsigned kModeAt = 0x4u;
constexpr unsigned kRecordsAt = 0x24u;
constexpr unsigned kCountAt = 0x1eu;

// 0x0089096C is 1.0f, and it is only ever the numerator of the step.
#if defined(__x86_64__)
constexpr float kOneValue = 1.0f;
#else
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);
#endif

// How many times the whole thing is done over, and the argument the object is
// told at the start and the end of each pass.
constexpr unsigned kPasses = 4u;
constexpr int kPassMark = 0x10;

// A forward byte copy done the way the original does it, with the string move
// rather than a call, because the original makes none; `__builtin_memcpy` of
// a size the compiler cannot fold would also turn into a link error.
inline void CopyForward(void* destination, const void* source, unsigned size) {
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(size)
                     :
                     : "memory", "cc");
}

}  // namespace

// 0x00658300 -- tell the object a pass is starting or ending. This in ecx,
// `ret 0x4`.
using MarkPassFn = void NFS_THISCALL(void* self, int what);

// 0x00653790 -- read the curve at a position. This in ecx -- the two-word pair
// above -- `ret 0x4`, one float on the stack, and the answer on the register
// stack.
using SampleFn = float NFS_THISCALL(const Curve* curve, float position);

// 0x006497B0 -- write one sampled value into a record. This in ecx, `ret 0xC`:
// the record, the value, and a zero. The zero is pushed before the sample call
// and sits under it the whole time, which is how the original spends one push
// on two calls.
using StoreSampleFn = void NFS_THISCALL(void* self, void* record, float value,
                                        int how);

// 0x007C66D0 and 0x007C7250 -- the CRT's allocator. Cdecl, bare `ret`.
using AllocFn = void*(unsigned size);
using FreeFn = int (void* block);

// ---------------------------------------------------------------------------
// 0x006586B0 -- run the object's own curve through itself four times.
//
// One pass reads the field at +0x0C of every sixteen-byte record, pairs each
// with its ordinal, and hands the run of pairs to 0x00653790 as a curve. The
// curve is then resampled at evenly spaced positions -- position i is
// `i * last * step`, where `last` is the field of the final pair and `step` is
// one over the divisor -- and each sample is written into a scratch array
// through 0x006497B0. The scratch is copied back over the records, and the
// whole thing is done again, four times in all.
//
// The mode at +0x04 decides two counts that are not the same one. When it is
// one, the run has as many knots as there are records and the divisor is one
// less; otherwise the run has one more knot than there are records and the
// divisor is the record count itself. The resampling loop always runs over the
// record count, so in the second case the last knot of the run is built out of
// a record that does not exist -- the loop that fills the run is bounded by
// the knot count, not by the record count. That is the original's arithmetic
// and it is kept.
//
// The fill loop is four knots to a turn in the original, with a fifth copy of
// the same body for the remainder; both write the same pairs in the same
// order, so it is one loop here.
//
// The scratch is copied back with `rep movsd` and a byte remainder. Sixteen
// bytes a record makes the remainder always zero, and a plain byte move gives
// the same bytes.
//
// Neither allocation is checked, and neither is checked here.
//
// thiscall, bare `ret`: no arguments. Nothing calls it by address in the
// image, so nothing reads eax.
// ---------------------------------------------------------------------------

void NFS_THISCALL ResampleCurveFourTimes_6586b0(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    const unsigned records = At<unsigned short>(self, kCountAt);
    const int mode = At<int>(self, kModeAt);

    unsigned knots;
    int divisor;
    if (mode == 1) {
        knots = records;
        divisor = static_cast<int>(records) - 1;
    } else {
        knots = records + 1u;
        divisor = static_cast<int>(records);
    }

    const float step = static_cast<float>(
        static_cast<NFS_CURVE_REAL>(NFS_CURVE_kOne) /
        static_cast<NFS_CURVE_REAL>(divisor));

    Knot* const run =
        static_cast<Knot*>(NFS_CURVE_ALLOCATE(knots * 8u));
    unsigned char* const scratch = static_cast<unsigned char*>(
        NFS_CURVE_ALLOCATE(records * kRecordSize));

    const Curve curve = {run, static_cast<int>(knots)};

    for (unsigned pass = kPasses; pass != 0u; --pass) {
        ::nfs::Named<MarkPassFn>(&::nfs::math::MeasureSpline_658300)(self, kPassMark);

        for (unsigned knot = 0; knot < knots; ++knot) {
            const unsigned char* const record =
                At<unsigned char*>(self, kRecordsAt) + knot * kRecordSize;
            __builtin_memcpy(&run[knot].value, record + kFieldAt, 4);
            run[knot].index = static_cast<float>(static_cast<int>(knot));
        }

        // The field of the final knot, read where the original reads it: eight
        // bytes below the end of the run. With no records at all that is one
        // pair below the run, which the original reads just the same.
        const unsigned char* end =
            reinterpret_cast<const unsigned char*>(run) + knots * 8u;
        __asm__("" : "+r"(end));
        float last;
        __builtin_memcpy(&last, end - 8, 4);

        for (unsigned index = 0; index < records; ++index) {
            const float position = static_cast<float>(
                static_cast<NFS_CURVE_REAL>(static_cast<int>(index)) * last * step);
            const float sampled =
                NFS_CURVE_SAMPLE(&curve, position);
            NFS_CURVE_STORE(
                self, scratch + index * kRecordSize, sampled, 0);
        }

        CopyForward(At<void*>(self, kRecordsAt), scratch,
                    records * kRecordSize);
    }

    ::nfs::Named<MarkPassFn>(&::nfs::math::MeasureSpline_658300)(self, kPassMark);
    NFS_CURVE_RELEASE(run);
    NFS_CURVE_RELEASE(scratch);

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x006586b0, nfs::math::ResampleCurveFourTimes_6586b0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x006586b0, nfs::math::ResampleCurveFourTimes_6586b0);
#endif
