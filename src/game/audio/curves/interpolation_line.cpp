#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/curves/interpolation_line.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
using RawWord = unsigned __attribute__((may_alias));
unsigned ReadWord(const void* source) {
    return *static_cast<const volatile RawWord*>(source);
}
void WriteWord(void* target, unsigned word) {
    *static_cast<volatile RawWord*>(target) = word;
}
}  // namespace

// 0x004b0280: initialize the embedded record in the native store order.
InterpolationLine* InterpolationLine::Reset() {
    WriteWord(&value, 0u);
    WriteWord(&elapsed, 0u);
    WriteWord(&from, 0u);
    WriteWord(&to, 0u);
    WriteWord(&duration, 0u);
    WriteWord(&shape, 0u);
    static_cast<volatile InterpolationLine*>(this)->complete = 1;
    return this;
}

// 0x004b02b0: raw endpoint words preserve payloads until interpolation uses them.
void InterpolationLine::Initialize(unsigned firstWord, unsigned secondWord,
                                   int milliseconds, unsigned shapeWord) {
    const long double seconds = static_cast<long double>(milliseconds) *
                                Constant(NFS_AT_INT(earlySharedFloat0p001));
    static_cast<volatile InterpolationLine*>(this)->duration = static_cast<float>(seconds);
    // Native JP on status mask 0x41 retains unordered values.
    if (seconds <= Constant(NFS_AT_INT(sharedFloatZero))) {
        WriteWord(&duration, 0x3c23d70au);
    }
    WriteWord(&to, secondWord);
    WriteWord(&from, firstWord);
    WriteWord(&shape, shapeWord);
    static_cast<volatile InterpolationLine*>(this)->complete = 0;
    WriteWord(&value, firstWord);
    WriteWord(&elapsed, 0u);
}

// 0x004b0300: retain the starting value as bits, including NaN payloads.
void InterpolationLine::Rewind() {
    const unsigned start = ReadWord(&from);
    WriteWord(&elapsed, 0u);
    static_cast<volatile InterpolationLine*>(this)->complete = 0;
    WriteWord(&value, start);
}

// 0x004b0320: wide elapsed feeds the comparison and interpolation after FST.
void InterpolationLine::Advance(unsigned stepWord) {
    const float step = __builtin_bit_cast(float, stepWord);

    if (complete != 0) {
        return;
    }

    const float length = duration;
    const long double moved =
        static_cast<long double>(step) + elapsed;
    const bool past = moved > length;
    static_cast<volatile InterpolationLine*>(this)->elapsed = static_cast<float>(moved);
    if (past) {
        WriteWord(&value, ReadWord(&to));
        static_cast<volatile InterpolationLine*>(this)->complete = 1;
        return;
    }

    const float source = from;
    const float target = to;
    const int curveShape = shape;

    if (curveShape == 1) {
        const long double part = moved / length;
        value = static_cast<float>(
            (static_cast<long double>(target) - source) * part * part + source);
        return;
    }

    if (curveShape == 2) {
        const long double part =
            static_cast<long double>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) / length * moved;
        const long double back = part - Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        const long double shaped = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - back * back;
        value = static_cast<float>(
            shaped * (static_cast<long double>(target) - source) + source);
        return;
    }

    if (curveShape == 5) {
        volatile float span = static_cast<float>(static_cast<long double>(target) - source);
        const long double part = moved / length;
        int index = math::IntegerConversion::ToInt32(part * Constant(NFS_AT_INT(rdata_008969BC)));
        if (index <= 0) {
            index = 0;
        } else if (index > 0x7fff) {
            index = 0x7fff;
        }
        const int drawn = ::nfs::CodeAt<int(int, int, int)>(0x004e42a0u)(3, index, 0);
        value = static_cast<float>(
            static_cast<long double>(drawn) * Constant(NFS_AT_INT(sharedSigned16NormalizationScale)) * span +
            static_cast<volatile InterpolationLine*>(this)->from);
        return;
    }

    const long double part = moved / length;
    value =
        static_cast<float>((static_cast<long double>(target) - source) * part + source);
}

// 0x004ba340: publish the target, advance, then latch it on completion.
void InterpolationLine::AdvanceTo(unsigned stepWord, unsigned targetWord) {
    WriteWord(&to, targetWord);
    Advance(stepWord);
    if (complete != 0) WriteWord(&value, targetWord);
}
}  // namespace nfs::audio

#endif
