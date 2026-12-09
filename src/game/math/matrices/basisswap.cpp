#include "game/math/calculation.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

// A change of basis on a four-by-four matrix, written out in full.
//
// Two addresses, and the same three hundred and sixty-five bytes at both --
// byte for byte, not merely instruction for instruction. The body is straight
// line, without a single branch, so there is nothing relative in it to make
// the two encodings differ and nothing to tell them apart at run time. One
// implementation stands for both.
//
// What it does is a permutation with signs, and it is the same permutation on
// every row:
//
//     (x, y, z, w)  ->  (-y, z, x, w)
//
// The rows themselves move as well -- the second row of the source becomes the
// first of the answer, the third becomes the second, the first becomes the
// third, and the fourth stays where it is -- and the row that lands first is
// negated once more in its three leading components. That last negation is the
// only thing the constant at 0x00890DA8 does: it is -1.0f, and the original
// multiplies by it rather than spelling out an fchs, because the three values
// it applies to are loaded together.
//
// Column three is carried through untouched in every row, which is what says
// the operation is a basis change and not a general transform: the translation
// and the homogeneous column keep their places while the axes are relabelled.
//
// The original copies all sixteen words of the source into its own frame
// before it writes a single word of the answer -- eighty bytes of stack for
// sixty-four bytes of matrix -- and that is not incidental. It is what lets
// the two arguments be the same matrix. The locals below say the same thing,
// and for the same reason; see `make alias` and the note in docs/WORKFLOW.md
// about ChangeBasis.
//
// The sixteen are not copied the same way, and the difference is visible only
// on a signalling not-a-number. Seven of them never leave a general register:
// the first row's lead, through and last, the second row's last, and the
// place's lead, through and last. Nine go through the register stack -- three
// of them because they are multiplied, and six because the original loads them
// with `fld` and puts them back with `fstp` for no arithmetic at all. A load
// quietens a signalling value; a `mov` carries it as it stands. So the two
// kinds of move are written apart below, each named by the address it is read
// off.
//
// The stand says the seven and only the seven: written as plain float copies
// they all came back quietened, seven cells out of sixteen. The other nine
// GCC happened to route through the register stack of its own accord, which is
// the same accident of code generation the eighty-two message posters ran on,
// so they are pinned here rather than left to it.

namespace nfs::math {

// The rows, as the code reads them: four floats each, sixteen in all. The
// struct is at namespace scope rather than in an unnamed namespace: it is in
// the signature of the replacement, and a type with no linkage there would
// leave the replacement's own name internal and invisible to `make abi`.
struct Matrix44 {
    float m[16];
};

// -1.0f, read from where the original reads it.
inline float MinusOne() {
#if defined(__x86_64__)
    // Keep multiplication: negation would flip a NaN sign unlike FMUL.
    static const volatile float negativeOne = -1.0f; // 0x00890da8.
    return negativeOne;
#else
    return *reinterpret_cast<const float*>(NFS_AT_INT(earlySharedFloatNegativeOne));
#endif
}

namespace {

inline Calculation Wide(float value) { return value; }

// One `fstp` of the original into four bytes.
inline float Narrow(Calculation value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// A value the original carries through the register stack rather than through
// a general register, without doing any arithmetic on it on the way. For a
// number the two routes are the same; for a signalling not-a-number they are
// not, because the load quietens it.
inline float ThroughCoprocessor(float value) {
#if defined(__x86_64__)
    volatile Calculation widened = value;
    return Narrow(widened);
#else
    return Narrow(Wide(value));
#endif
}

// A value the original carries through a general register: the four bytes as
// they stand, whatever they mean.
inline unsigned WordOf(const float* row, unsigned index) {
    unsigned bits = 0;
    __builtin_memcpy(&bits, row + index, sizeof bits);
    return bits;
}

inline void PutWord(float* row, unsigned index, unsigned bits) {
    __builtin_memcpy(row + index, &bits, sizeof bits);
}

}  // namespace

void SwapBasis(const Matrix44* source, Matrix44* result) {
    const float* const m = source->m;
    const float k = MinusOne();

    // The three the constant applies to, loaded together at 0x0047BA10,
    // 0x0047BA21 and 0x0047BA31 and multiplied where they lie.
    const float scaledLead = m[4] * k;
    const float scaledAcross = m[5] * k;
    const float scaledThrough = m[6] * k;

    // The six the original loads and puts back untouched: `fld [eax+0x1c]` at
    // 0x0047B9FA, `[eax+0x20]` at 0x0047BA00, `[eax+0x24]` at 0x0047BA03 and
    // `[eax+0x28]` at 0x0047BA0D, and the two it takes back off its own frame
    // to negate -- `fld [esp+0x34]` at 0x0047BAB1 and `[esp+0x44]` at
    // 0x0047BB0A.
    const float firstLast = ThroughCoprocessor(m[7]);
    const float secondLead = ThroughCoprocessor(m[8]);
    const float secondAcross = ThroughCoprocessor(m[9]);
    const float secondThrough = ThroughCoprocessor(m[10]);
    const float firstAcross = ThroughCoprocessor(m[1]);
    const float placeAcross = ThroughCoprocessor(m[13]);

    // The seven that go by `mov` alone: 0x0047BA2F, 0x0047BA54, 0x0047BA48,
    // 0x0047BA1E, 0x0047BA5F, 0x0047BA77 and 0x0047BA80.
    const unsigned firstLead = WordOf(m, 0);
    const unsigned firstThrough = WordOf(m, 2);
    const unsigned firstSpare = WordOf(m, 3);
    const unsigned secondSpare = WordOf(m, 11);
    const unsigned placeLead = WordOf(m, 12);
    const unsigned placeThrough = WordOf(m, 14);
    const unsigned placeSpare = WordOf(m, 15);

    // Everything above is read before anything below is written, which is what
    // lets the answer be the source.
    float* const out = result->m;

    out[0] = -scaledAcross;
    out[1] = scaledThrough;
    out[2] = scaledLead;
    out[3] = firstLast;

    out[4] = -secondAcross;
    out[5] = secondThrough;
    out[6] = secondLead;
    PutWord(out, 7, secondSpare);

    out[8] = -firstAcross;
    PutWord(out, 9, firstThrough);
    PutWord(out, 10, firstLead);
    PutWord(out, 11, firstSpare);

    out[12] = -placeAcross;
    PutWord(out, 13, placeThrough);
    PutWord(out, 14, placeLead);
    PutWord(out, 15, placeSpare);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0047b9f0, nfs::math::SwapBasis);
NFS_DIAGNOSTIC_CODE(0x0047b9f0, nfs::math::SwapBasis);
NFS_BIND_CODE(0x0047bb60, nfs::math::SwapBasis);
NFS_DIAGNOSTIC_CODE(0x0047bb60, nfs::math::SwapBasis);
