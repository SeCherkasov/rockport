#include <bit>
#include "game/car/powertrain/engine_drivetrain.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
float PeakSample_66c180(void* source, void* subject, float* end, void* context);;
using PeakSample_66c180Fn = float(void* source, void* subject, float* end, void* context);;
}  // namespace nfs::attrib
namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);;
using InverseLerp_401ae0Fn = float(float value, float low, float high);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// A twenty-first slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x00673120, which walks a curve at even steps and averages a
// weighted product over the samples it visits.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00452940, Attrib_ArrayGetCount: `movzx eax, WORD PTR [ecx+2]`, so the
// count is sixteen bits and every comparison against it is unsigned.

// 0x006269B0, Attrib_DefaultValuePtr: answers 0x009205E0 whatever it is asked.

// 0x0066C180. Answers the extent of the run and fills the word it is given
// with where the run ends. Everything below is skipped when it answers
// nothing.
//
// Its answer, and the answers of the other two below, are declared
// `long double` because that is where the original leaves them -- in st(0) --
// and because nothing here takes them out of it. The width of the three is not
// the same, and the reason is not the same for all three either. 0x0066BCC0
// ends on `fmul` (0x0066BE41, 0x0066BECE), so its answer really is a product
// at eighty bits and the multiply chain below consumes it as it stands. The
// other two answer narrow: every exit of 0x0066C180 is an `fld` of four bytes
// (`ds:0x890968` at 0x0066C19F, `[esp+0xc]` at 0x0066C2C1), and so is every
// exit of 0x00401AE0. Narrow they may be, but `float` here would still be the
// wrong word: the caller compares what comes back without putting it down
// (`fcomp DWORD PTR ds:0x890968` at 0x0067314A, straight after the `call`),
// and naming the narrow type would make GCC round-trip it through memory where
// the original does not go near memory at all. Same bits either way; fewer
// instructions this way, and the same ones the original has.
using ExtentFn = float(void* source, void* subject, float* end,
                             void* context);

// 0x00401AE0. A three-argument ramp; the original reads the answer as the
// fraction of the way the cursor has come.
using RampFn = float(float cursor, float start, float end);

// 0x0066BCC0. Samples the subject at the cursor.

}  // namespace

// 0x00673120. Answers zero when there is nothing to average.
//
// The array hangs off +0x08 of the first argument and carries the run in three
// floats of its own: +0x54 where it ends, +0x58 the hard stop for the walk,
// and +0x5C where it starts. Its elements are dwords beginning eight bytes
// into it, which is why the offset the loop carries starts at eight and steps
// by four.
//
// The step is the run divided by one less than the count. The original guards
// that `fild` with the unsigned fix-up at 0x00891214, which cannot fire: the
// function has already answered zero for a count of one or less, so the
// divisor is at least one. It is left out for that reason and no other.
//
// Each pass, when the fourth argument is set and the cursor has not yet
// reached the end 0x0066C180 reported, contributes nothing and only advances.
// Otherwise the pass weighs the sample: the ramp of the cursor between the
// array's start and that end, subtracted from one, scaled by the value at
// +0x6C of the third argument's own +0x08, plus one. The sample itself is that
// weight times the array element times one plus what 0x0066BCC0 answers, and
// the divisor counts passes rather than weight -- the original adds a literal
// one to it, not the weight.
//
// The walk stops when the cursor passes +0x58 or when the index reaches the
// count, whichever comes first, and the count is asked again on every pass.
//
// Both comparisons are written so that an unordered answer goes the way the
// original's flag test sends it: the walk continues on a NaN cursor and the
// gate skips the pass, because the original tests C0 alone in both places.
long double AverageWeightedSamples_673120(void* source, void* subject,
                                          void* context, unsigned char gate,
                                          void* extra) {
    if (static_cast<const Array*>(At<void*>(source, 0x08u))->Count() <= 1) {
        return 0.0f;
    }

    float end;
    if (::nfs::Named<::nfs::attrib::PeakSample_66c180Fn>(&::nfs::attrib::PeakSample_66c180)(source, subject, &end, extra) <= 0.0f) {
        return 0.0f;
    }

    const float scale = At<float>(At<void*>(context, 0x08u), 0x6cu);

    void* const array = At<void*>(source, 0x08u);
    float cursor = At<float>(array, 0x5cu);
    float total = 0.0f;
    float samples = 0.0f;

    const int divisor =
        static_cast<int>(static_cast<const Array*>(array)->Count()) - 1;
    // `fstp DWORD PTR [esp+0x24]` at 0x006731B6: the step is put down as four
    // bytes and every pass reads that copy. Naming the type is not the
    // rounding -- at -O3 GCC drops the narrowing where it feels like it -- so
    // the slot spells it out.
    volatile float stepSlot = static_cast<float>(
        (static_cast<long double>(At<float>(array, 0x54u)) -
         At<float>(array, 0x5cu)) /
        divisor);
    const float step = stepSlot;

    if (static_cast<const Array*>(At<void*>(source, 0x08u))->Count() == 0) {
        return 0.0f;
    }

    unsigned offset = 8;
    unsigned index = 0;

    for (;;) {
        if (gate == 0 || cursor >= end) {
            void* const holder = At<void*>(source, 0x08u);

            // `fstp DWORD PTR [esp+0x24]` at 0x00673216 puts the weight down
            // as four bytes, and `fmul DWORD PTR [esp+0x24]` at 0x0067325A
            // picks that copy back up: the value that multiplies the element
            // is the rounded one, not what the register stack still holds.
            // The arithmetic above it is wide -- `fsubr`, `fmul`, `fadd` all
            // run on the stack -- so the widening and the rounding are both
            // spelled out, and the slot is what does the rounding.
            volatile float weightSlot = static_cast<float>(
                (1.0L - ::nfs::Named<::nfs::math::InverseLerp_401ae0Fn>(&::nfs::math::InverseLerp_401ae0)(
                            cursor, At<float>(holder, 0x5cu), end)) *
                    scale +
                1.0f);
            const float weight = weightSlot;

            const float* element;
            if (index < static_cast<const Array*>(holder)->Count()) {
                element = reinterpret_cast<const float*>(
                    static_cast<unsigned char*>(holder) + offset);
            } else {
                element = static_cast<const float*>(DefaultValuePtr(4));
            }

            // Both accumulators go back into their own frame slots --
            // `fstp DWORD PTR [esp+0x18]` at 0x00673262 and
            // `fstp DWORD PTR [esp+0x10]` at 0x00673270 -- so each pass adds
            // to the rounded carry, not to a wide one held over.
            volatile float totalSlot = static_cast<float>(
                (::nfs::car::EngineTuning::Boost({
                     reinterpret_cast<unsigned>(source), reinterpret_cast<unsigned>(subject),
                     std::bit_cast<unsigned>(cursor), 0x3f800000u,
                     reinterpret_cast<unsigned>(extra), 0}) +
                 1.0f) *
                    *element * weight +
                total);
            total = totalSlot;
            volatile float samplesSlot = static_cast<float>(samples + 1.0L);
            samples = samplesSlot;
        }

        // `fst DWORD PTR [esp+0x30]` at 0x0067327F, without the pop: the
        // rounded copy becomes the cursor, and the comparison below is made
        // against what stayed on the stack at full width.
        const long double advanced = static_cast<long double>(step) + cursor;
        volatile float cursorSlot = static_cast<float>(advanced);
        cursor = cursorSlot;
        if (advanced >= At<float>(At<void*>(source, 0x08u), 0x58u)) {
            break;
        }

        offset += 4;
        ++index;
        if (index >= static_cast<const Array*>(At<void*>(source, 0x08u))->Count()) {
            break;
        }
    }

    if (!(samples > 0.0f)) {
        return 0.0f;
    }
    return static_cast<long double>(total) / samples;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00673120, nfs::attrib::AverageWeightedSamples_673120);
NFS_DIAGNOSTIC_CODE(0x00673120, nfs::attrib::AverageWeightedSamples_673120);
