#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widescreen.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// A twelfth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band and the habits of the original that recur
// across it.
//
// One body: 0x006C0160, which lays four corners of a rotated square into a
// vertex block.
//
// Which of the values below are `float` and which are `long double` is not a
// matter of taste. MSVC 7.1 rounds a value only when it stores it, and this
// body stores some of its intermediates and keeps others on the register
// stack: the half-diagonal, the sum of the two rotated half-extents and the
// vertical centre all pass through a stack slot and come back rounded, while
// their difference and the horizontal centre never leave the register stack
// and stay at eighty bits to the end. Writing all six as `float` would round
// two of them a step early, and writing all six as `long double` would fail to
// round the four the original rounds.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// One `fstp` of the original into four bytes. Naming the type is not enough
// at -O3; the volatile slot is what makes the store happen.
inline long double Wide(float value) { return value; }

inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x0045DB30 and 0x0045DBF0, the sine and the cosine of a sixteen-bit packed
// angle. Both take a whole dword and read the low word of it, so the argument
// is written as an int: that is the push the original makes.
using SineFn = float(int);
using CosineFn = long double(int);


}  // namespace

// 0x006C0160. Writes the four corners of a square of side `record[+0x0C]`,
// centred on the point the caller names offset by the record's own offset,
// turned by the record's angle less a lean that grows with where the centre
// sits across the screen, into the vertex block `out`.
//
// The record, at the offsets this body reads:
//
//     +0x00  a word; when it is zero the span argument is raised to the
//            record's own size if that is the larger of the two
//     +0x08  the brightness the fade is taken against, and its sign picks
//            which of the two ways the alpha byte is worked out
//     +0x0C  the side of the square
//     +0x10  offset added to the centre across, +0x14 the one added down
//     +0x18, +0x19, +0x1A  three colour bytes, one per channel
//     +0x1C  a sixteen-bit angle
//     +0x20  how far the lean follows the screen position
//
// The vertex block gets four sixteen-byte vertices at +0x00, +0x10, +0x20 and
// +0x30 -- two floats of position and the word 0x3F7FBE77 at +0x08 of each,
// which is a hair under one and is written as the bit pattern the original
// writes -- and four colours of four bytes at +0x80, the first three taken
// from the record and the fourth the alpha this body computes. Everything
// between +0x3C and +0x7F is left as it was found.
//
// The lean is the ratio of where the centre sits across the screen -- span
// plus the horizontal argument over twice the span plus the 640 at 0x008AE8F8
// -- scaled by the record's own +0x20 and by the -65536 at 0x00894230, which
// is what turns a fraction of a turn into the packed angle the sine and the
// cosine want. Every one of the three arguments the ratio is built from is
// used again afterwards for something else, and the span argument in
// particular is used only here.
//
// The alpha is the fade the caller asks for, one less the last argument, taken
// against the record's brightness. A negative brightness scales it by the -256
// at 0x00894234; anything else scales it by the object's own +0x18 and by the
// 256 at 0x008ADF80. Only the low byte of either answer reaches the vertices.
//
// The stand found this body a bit off in two of its four corners on a hundred
// and forty-eight runs of five hundred and ninety-seven, and every step of the
// diagnosis was the same mistake in a different place: a width named and not
// forced. The centre's first component is the one that mattered -- it is the
// only value here that stays on the register stack across the whole tail, and
// it was written as a `long double` name over an addition of two floats, which
// the language settles at float and GCC rounded. Three more were pinned in
// passing: the half-diagonal, the sine and the sum are each stored by the
// original and read back, and none of the three narrowed on the type alone.
//
// What the stand holds, each measured by putting the mistake back: rounding
// the difference gives a hundred and three mismatched runs, leaving the sum
// wide gives a hundred and eighty-five, and rounding the cosine gives four
// hundred and fifty-two.
//
// What it does not hold is the strictness of the span test. The two readings
// part only where the two spans compare equal, and there they store the same
// bits, or where one of them is a not-a-number, and there both readings leave
// the caller's span alone. That one rests on 0x006C0192.
//
// The two arguments the original reuses as scratch -- it stores the fade over
// the last argument's slot and the half-diagonal over the span's -- are
// ordinary locals here; nothing outside the frame can see the difference.
void NFS_THISCALL BuildRotatedQuad_6c0160(void* self, void* out,
                                          const void* record, float span,
                                          float across, float down,
                                          float opacity) {
    const float brightness = At<float>(record, 0x08u);
    const float fade = (1.0f - opacity) * brightness;

    // The span the lean is measured against is the caller's, unless the record
    // is of the kind that carries its own and its own is larger. The test is
    // `record[+0x0C] > span`, and a span that compares unordered against it
    // leaves the caller's value alone, which is what `>` answers too.
    if (At<int>(record, 0x00u) == 0 && At<float>(record, 0x0cu) > span) {
        span = At<float>(record, 0x0cu);
    }

    // WidescreenFix 0x006C9C45 updates the shared float at 0x008AE8F8.
    const int lean = ::nfs::math::IntegerConversion::ToInt32(
        (span + across) / (span + span + ::nfs::frontend::widescreen::AutosculptWidth()) *
        At<float>(record, 0x20u) * Constant(NFS_AT(rdata_00894230)));

    // Stored at 0x006C01CB and read back twice, so it meets four bytes here.
    const float half = Narrow(At<float>(record, 0x0cu) *
                              Wide(Constant(NFS_AT(sharedGeneralHalf))));

    const int packed = static_cast<unsigned short>(
        At<unsigned short>(record, 0x1cu) -
        static_cast<unsigned short>(lean));

    // Which of the two keeps the register stack's width is not a choice: the
    // sine is stored at 0x006C01D5 and read back at 0x006C01E3, while what
    // 0x0045DBF0 leaves behind is multiplied where it lies (`fmul [esp+0x24]`
    // at 0x006C01DF) and never stored at all.
    const float sine = Narrow(::nfs::CodeAt<SineFn>(0x0045db30u)(packed));
    const long double cosine = ::nfs::CodeAt<CosineFn>(0x0045dbf0u)(packed);

    // Both helpers write their answer back over the dword they were handed --
    // 0x0045DBF0 adds a quarter turn to the slot before it falls into
    // 0x0045DB30, and 0x0045DB30 narrows the slot to its low word -- so the
    // second call must not be given the slot the first one left behind. GCC
    // stores the angle into the outgoing slot afresh before each of the two
    // calls, which was read out of the object this file compiles to and not
    // assumed.
    const long double alongEdge = cosine * half;
    const long double acrossEdge = static_cast<long double>(sine) * half;

    // Rounded, because the original stores it and reads it back four times.
    // The cast alone did not do it: at -O3 GCC left the sum on the register
    // stack and a hundred and forty-eight runs of the stand came back a bit
    // wide, all of them in the two corners the sum reaches.
    const float sum = Narrow(alongEdge + acrossEdge);
    // Not rounded: this one never leaves the register stack.
    const long double difference = alongEdge - acrossEdge;

    // Not narrowed: 0x006C021A leaves it on the register stack and every one
    // of the four corners reads it from there. Naming the type `long double`
    // is not enough -- both halves of the sum are floats, so the addition
    // itself is a float expression and GCC is free to round it, and it did:
    // the two corners that pair this with the sum came back a bit off on a
    // hundred and forty-eight runs. The widening has to be in the operand.
    const long double centreX = across + Wide(At<float>(record, 0x10u));
    // Narrowed, unlike the other one: `fstp [esp+0x1c]` at 0x006C022F.
    const float centreY = Narrow(down + Wide(At<float>(record, 0x14u)));

    const unsigned char red = At<unsigned char>(record, 0x18u);
    const unsigned char green = At<unsigned char>(record, 0x19u);
    const unsigned char blue = At<unsigned char>(record, 0x1au);

    long double scaled;
    if (brightness < 0.0f) {
        scaled = fade * Constant(NFS_AT(rdata_00894234));
    } else {
        scaled = fade * At<float>(self, 0x18u) * Constant(NFS_AT(rdata_008ADF80));
    }
    const unsigned char alpha =
        static_cast<unsigned char>(::nfs::math::IntegerConversion::ToInt32(scaled));

    At<unsigned>(out, 0x08u) = 0x3f7fbe77u;
    At<unsigned>(out, 0x18u) = 0x3f7fbe77u;
    At<unsigned>(out, 0x28u) = 0x3f7fbe77u;
    At<unsigned>(out, 0x38u) = 0x3f7fbe77u;

    At<float>(out, 0x00u) = static_cast<float>(centreX - sum);
    At<float>(out, 0x04u) = static_cast<float>(centreY - difference);
    At<float>(out, 0x10u) = static_cast<float>(centreX + difference);
    At<float>(out, 0x14u) = centreY - sum;
    At<float>(out, 0x20u) = static_cast<float>(sum + centreX);
    At<float>(out, 0x24u) = static_cast<float>(centreY + difference);
    At<float>(out, 0x30u) = static_cast<float>(centreX - difference);
    At<float>(out, 0x34u) = centreY + sum;

    At<unsigned char>(out, 0x80u) = red;
    At<unsigned char>(out, 0x81u) = green;
    At<unsigned char>(out, 0x82u) = blue;
    At<unsigned char>(out, 0x83u) = alpha;
    At<unsigned char>(out, 0x84u) = red;
    At<unsigned char>(out, 0x85u) = green;
    At<unsigned char>(out, 0x86u) = blue;
    At<unsigned char>(out, 0x87u) = alpha;
    At<unsigned char>(out, 0x88u) = red;
    At<unsigned char>(out, 0x89u) = green;
    At<unsigned char>(out, 0x8au) = blue;
    At<unsigned char>(out, 0x8bu) = alpha;
    At<unsigned char>(out, 0x8cu) = red;
    At<unsigned char>(out, 0x8du) = green;
    At<unsigned char>(out, 0x8eu) = blue;
    At<unsigned char>(out, 0x8fu) = alpha;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006c0160, nfs::math::BuildRotatedQuad_6c0160);
NFS_DIAGNOSTIC_CODE(0x006c0160, nfs::math::BuildRotatedQuad_6c0160);

#endif
