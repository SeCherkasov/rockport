#include "core/original_data/shared/shared_float_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// Two bodies out of the geometry stretch of batch 14.
//
// 0x005C8E70 inverts a 4x4 matrix in place; 0x00584E60 rebuilds the four
// clipping planes of a screen-space quad that belongs to a user-interface
// object. They share nothing but their taste for the x87 stack, and they are
// here together because both are pure arithmetic over memory the caller owns.

namespace nfs::dead {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The two halves of writing x87 code in C++.
//
// `Wide` on the first operand of a product or a sum keeps the whole
// expression at the width of the register stack: naming a `long double`
// variable does not do that, because an expression built of floats is a float
// expression, and GCC will spill it with `fstps` at the first shortage of
// registers.
//
// `Narrow` is the opposite and stands for one `fst`/`fstp` into a frame slot
// of the original. The volatile slot is not decoration: at -O3 a
// `static_cast<float>` of a float expression converts nothing at all.
inline long double Wide(float value) { return value; }

inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x005C8E70 -- invert a 4x4 matrix in place.
//
// One argument on the stack and a bare `ret`, so cdecl. The argument is the
// matrix, sixteen floats in row-major order: m[r][c] lives at r*16 + c*4.
// Nothing is returned: the two exits leave whatever the arithmetic left in
// eax, and the original has no callers that read it (the address is reached
// through a pointer, not a `call` anywhere in the image).
//
// The determinant comes from 0x005C8D40, which takes the matrix on the stack
// and answers on the x87 stack -- so `float(void*)` here. The original keeps
// the matrix pointer in ecx across that call, which says the callee does not
// write ecx; we keep it in a local and do not care.
//
// The singular test is written the way MSVC 7.1 wrote every unordered-aware
// comparison, and reading it wrong inverts the whole function:
//
//     fcom  ds:0x8910CC ; +1e-5     test ah,0x05 ; jp  -> continue
//     fcom  ds:0x891108 ; -1e-5     test ah,0x41 ; je  -> return
//
// `test ah,5` looks at C0 and C2, and `jp` fires on even parity: zero bits
// (greater or equal) or both (unordered). So the first branch continues when
// det >= 1e-5 or det is a NaN. Only a determinant below +1e-5 reaches the
// second, where `test ah,0x41` looks at C0 and C3 and `je` fires when neither
// is set -- strictly greater. det > -1e-5 there means |det| < 1e-5, and the
// matrix is left exactly as it was.
//
// After that the body is one long cofactor expansion. Four elements of column
// zero stay on the x87 stack for the whole of it (m00, m10, m20, m30) along
// with 1/det; everything else is copied into the frame first, because the
// destination is the source and each written element would otherwise poison
// the elements still to come. We do the same with plain locals: reading all
// sixteen up front is what makes the in-place write safe.
//
// One MSVC habit shows through and is worth naming: the frame is 0x50 bytes,
// but the original also scribbles on its own incoming argument slot at
// [esp+0x54] -- first as a copy of m31, later as a temporary of the last
// block. Nothing depends on the argument after ecx is loaded, so the slot is
// free real estate. Here it is just another local.
//
// The three constants are the game's own: 1.0f at 0x0089096C and the two
// singularity limits. They are read from the image rather than spelled out, so
// that `make consts` sees the same addresses on both sides.
// ---------------------------------------------------------------------------

// The determinant answers on the x87 stack at its full width, and the two
// guards below read it there: `fcom` at 0x005C8E7D and 0x005C8E8D, with
// nothing stored in between. `fdiv st,st(1)` at 0x005C8EA7 then divides by
// that same wide value, so the reciprocal is wide as well.
using DeterminantFn = long double(void* matrix);

void InvertMatrix4x4_5c8e70(void* matrix) {
    float* m = static_cast<float*>(matrix);

    const long double det = ::nfs::CodeAt<DeterminantFn>(0x005c8d40u)(matrix);
    if (!(det >= NFS_OBJ(sharedFloat1eMinus5)) &&
        det > NFS_OBJ(sharedFloatNegative1eMinus5)) {
        return;
    }

    const long double k = NFS_OBJ(sharedUnitAndBaseInterface, .unity) / det;

    // Column zero -- the four the original keeps on the register stack.
    const float m00 = m[0], m10 = m[4], m20 = m[8], m30 = m[12];
    // Column one.
    const float m01 = m[1], m11 = m[5], m21 = m[9], m31 = m[13];
    // Column two.
    const float m02 = m[2], m12 = m[6], m22 = m[10], m32 = m[14];
    // Column three.
    const float m03 = m[3], m13 = m[7], m23 = m[11], m33 = m[15];

    // Every name below is a frame slot of the original, and the slot is the
    // point: each of these minors is STORED as four bytes and read back as
    // four bytes, so the products inside it round twice, not once. A few are
    // used once at full width as well -- an `fst` that stores without popping
    // -- and those carry a `w`-prefixed twin. Writing the block in plain
    // `float` locals rounds none of it: at -O3 an expression of floats never
    // leaves the coprocessor.
    //
    // The order of the three terms in each sum is the original's, and it is
    // not free either: floating-point addition does not associate, and four
    // of the sixteen answers here were assembled the other way round.

    // First block: the 2x2 minors of rows 1..3 over columns 2..3.
    const float p2c = Narrow(Wide(m22) * m33 - Wide(m23) * m32);
    const float p3c = Narrow(Wide(m13) * m32);
    const float p34 = Narrow(Wide(m33) * m12);
    const float p48 = Narrow(Wide(p3c) - p34);
    const long double w38 = Wide(m23) * m12 - Wide(m13) * m22;
    const float p38 = Narrow(w38);
    m[0] = ((w38 * m31 + Wide(p48) * m21) + Wide(p2c) * m11) * k;

    const float p30 = Narrow(Wide(m03) * m32 - Wide(m33) * m02);
    const float p44 = Narrow(Wide(m23) * m02);
    const float p40 = Narrow(Wide(m03) * m22);
    const long double w4c = Wide(p44) - p40;
    const float p4c = Narrow(w4c);
    m[1] = -((w4c * m31 + Wide(p30) * m21) + Wide(p2c) * m01) * k;

    // The two slots reused: 0x3c and 0x34 take the opposite differences.
    const float p3cAgain = Narrow(Wide(p34) - p3c);
    const long double w34 = Wide(m13) * m02 - Wide(m03) * m12;
    const float p34Again = Narrow(w34);
    m[2] = ((w34 * m31 + Wide(p3cAgain) * m01) + Wide(p30) * m11) * k;

    const long double w44 = Wide(p40) - p44;
    const float p44Again = Narrow(w44);
    m[3] = -((w44 * m11 + Wide(p34Again) * m21) + Wide(p38) * m01) * k;

    m[4] = -((Wide(p38) * m30 + Wide(p48) * m20) + Wide(p2c) * m10) * k;
    m[5] = ((Wide(p4c) * m30 + Wide(p30) * m20) + Wide(p2c) * m00) * k;
    m[6] = -((Wide(p34Again) * m30 + Wide(p3cAgain) * m00) +
             Wide(p30) * m10) * k;
    m[7] = ((Wide(p44Again) * m10 + Wide(p34Again) * m20) +
            Wide(p38) * m00) * k;

    // Second block: the same minors taken over columns 1 and 3. Here the
    // differences of two slots are never stored -- each is built again from
    // the pair and used at full width once.
    const float q4c = Narrow(Wide(m33) * m21 - Wide(m23) * m31);
    const float q44 = Narrow(Wide(m13) * m31);
    const float q48 = Narrow(Wide(m33) * m11);
    const float q34 = Narrow(Wide(m23) * m11 - Wide(m13) * m21);
    m[8] = (((Wide(q44) - q48) * m20 + Wide(q34) * m30) +
            Wide(q4c) * m10) * k;

    const float q40 = Narrow(Wide(m03) * m31 - Wide(m33) * m01);
    const float q38 = Narrow(Wide(m23) * m01);
    const float q3c = Narrow(Wide(m03) * m21);
    m[9] = -(((Wide(q38) - q3c) * m30 + Wide(q40) * m20) +
             Wide(q4c) * m00) * k;

    const float q4cAgain = Narrow(Wide(m13) * m01 - Wide(m03) * m11);
    m[10] = (((Wide(q48) - q44) * m00 + Wide(q4cAgain) * m30) +
             Wide(q40) * m10) * k;
    m[11] = -(((Wide(q3c) - q38) * m10 + Wide(q4cAgain) * m20) +
              Wide(q34) * m00) * k;

    // Third block: columns 1 and 2. The last minor here goes into the slot
    // that held m31, which the original no longer needs.
    const float r4c = Narrow(Wide(m32) * m21 - Wide(m22) * m31);
    const float r44 = Narrow(Wide(m12) * m31);
    const float r48 = Narrow(Wide(m32) * m11);
    const float r38 = Narrow(Wide(m22) * m11 - Wide(m12) * m21);
    m[12] = -(((Wide(r44) - r48) * m20 + Wide(r38) * m30) +
              Wide(r4c) * m10) * k;

    const float r54 = Narrow(Wide(m02) * m31 - Wide(m32) * m01);
    const float r3c = Narrow(Wide(m22) * m01);
    const float r40 = Narrow(Wide(m02) * m21);
    m[13] = (((Wide(r3c) - r40) * m30 + Wide(r54) * m20) +
             Wide(r4c) * m00) * k;

    const float r4cAgain = Narrow(Wide(m12) * m01 - Wide(m02) * m11);
    m[14] = -(((Wide(r48) - r44) * m00 + Wide(r4cAgain) * m30) +
              Wide(r54) * m10) * k;
    m[15] = (((Wide(r40) - r3c) * m10 + Wide(r4cAgain) * m20) +
             Wide(r38) * m00) * k;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x005c8e70, nfs::dead::InvertMatrix4x4_5c8e70);
NFS_DIAGNOSTIC_CODE(0x005c8e70, nfs::dead::InvertMatrix4x4_5c8e70);
