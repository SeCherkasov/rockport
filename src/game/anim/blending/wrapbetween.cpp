#if defined(__x86_64__)
#include "game/anim/blending/span_cursor.h"
namespace nfs::sweep39 {
float WrapBetween_49a7f0(float v,float l,float h){return anim::WrapBetween(v,l,h);}
int WrapCountBetween_49a870(float v,float l,float h){return anim::WrapCountBetween(v,l,h);}
void BlendTrackQuaternionAndTail_499c20(int n,float a,void*f,void*s,void*r,const unsigned*m){anim::BlendTrackQuaternionAndTail(n,a,f,s,r,m);}
void SeekTableSpan_49c290(void* self,float where){anim::SeekTableSpan(*static_cast<anim::SpanCursor*>(self),where);}
void UnpackPackedRotation_494930(const void* self,float* result){anim::UnpackPackedRotation(self,result);}
void SplitMatrixIntoRotation_492d40(const void* self,float* rotation,int* place){anim::SplitMatrixIntoRotation(self,rotation,place);}
float InvertMatrixFour_493b00(const void* self,float* result){return anim::InvertMatrixFour(self,result);}
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {

void* BlendFourAndNormalize(float amount, const void* first, const void* second,
                           void* result);
// 0x004939D0, geom13.cpp. The original hands it the matrix in eax alone and
// leaves the answer at the full width of the stack top.
long double NFS_REGPARM3 MatrixDeterminant(const void* matrix);
// 0x004948C0, geom4.cpp.
void RestoreQuaternionScalar(int negative, float* quaternion);
// 0x00492BB0, vecops.cpp -- the <3u, false> instantiation is the one at that
// address; the definition lives there and this declaration only names it.
template <unsigned Row, bool Transposed>
void MatrixToQuaternion(const float* matrix, float* result);

}  // namespace nfs::math

namespace nfs::sweep39 {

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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

}  // namespace

// 0x0049A7F0. The same fold with the bounds given rather than read: `low` is
// the second argument and `high` the third, and the span between them is
// formed once before either compare.
float NFS_STDCALL WrapBetween_49a7f0(float value, float low, float high) {
    const long double span = Wide(high) - low;

    if (value < low) {
        const long double distance = Wide(low) - value;
        const int spans = static_cast<int>(distance / span);
        return high - (distance - Wide(spans) * span);
    }

    if (value > high) {
        const long double distance = Wide(value) - high;
        const int spans = static_cast<int>(distance / span);
        return low + (distance - Wide(spans) * span);
    }

    return value;
}

// 0x0049A870. How many whole spans the fold above would take away: the count
// itself below the low bound, one more than the count above the high bound,
// and nothing in between. The bias of one is the original's, and it is there
// because a value past the high bound has already crossed one boundary before
// the first whole span is counted.
int NFS_STDCALL WrapCountBetween_49a870(float value, float low, float high) {
    const long double span = Wide(high) - low;

    if (value < low) { return static_cast<int>((Wide(low) - value) / span); }
    if (value > high) {
        return static_cast<int>((Wide(value) - high) / span) + 1;
    }
    return 0;
}

// 0x00499C20. The quaternion and the three floats at +0x20 of each element.
// The three are a plain linear blend and are written after the quaternion,
// which matters because 0x0048D7D0 may be handed the same object as both its
// second operand and its answer.
void BlendTrackQuaternionAndTail_499c20(int count, float amount, void* first,
                                        void* second, void* result,
                                        const unsigned* mask) {
    for (int index = 0; index < count; ++index) {
        if (mask != nullptr) {
            const unsigned bit = 1u << (static_cast<unsigned>(index) & 0x1fu);
            if ((mask[index >> 5] & bit) == 0) { continue; }
        }

        const unsigned step = 0x30u * static_cast<unsigned>(index);
        nfs::math::BlendFourAndNormalize(amount, &At<float>(first, step + 0x10),
                                         &At<float>(second, step + 0x10),
                                         &At<float>(result, step + 0x10));

        At<float>(result, step + 0x20) =
            (At<float>(second, step + 0x20) - Wide(At<float>(first, step + 0x20))) *
                amount +
            At<float>(first, step + 0x20);
        At<float>(result, step + 0x24) =
            (At<float>(second, step + 0x24) - Wide(At<float>(first, step + 0x24))) *
                amount +
            At<float>(first, step + 0x24);
        At<float>(result, step + 0x28) =
            (At<float>(second, step + 0x28) - Wide(At<float>(first, step + 0x28))) *
                amount +
            At<float>(first, step + 0x28);
    }
}

// ---------------------------------------------------------------------------
// 12. Walking a cursor over a table of records
// ---------------------------------------------------------------------------

// 0x0049C290. The position names a record and the fraction between it and the
// next one; the two neighbours are cached at +0x10 and +0x14, and stepping by
// one in either direction reuses the neighbour that is already there instead
// of reading the table twice.
//
// The reciprocal at +0x28 and +0x2C and the pair of words at +0x30 and +0x34
// are refreshed only when the record actually changes; the running total at
// +0x38 and the remainder at +0x40 are refreshed on every call.
void NFS_THISCALL SeekTableSpan_49c290(void* self, float where) {
    int index = static_cast<int>(where);
    if (index < 0) { index = 0; }

    const int count = At<int>(self, 0x1c);
    if (index >= count - 1) { index = count - 2; }

    const float fraction = Wide(where) - index;
    At<float>(self, 0x18) = fraction;

    if (index != At<int>(self, 0x20)) {
        void* const* const table = At<void* const*>(self, 0x0c);

        if (index == At<int>(self, 0x20) + 1) {
            At<void*>(self, 0x10) = At<void*>(self, 0x14);
            At<void*>(self, 0x14) = table[index + 1];
        } else if (index == At<int>(self, 0x20) - 1) {
            At<void*>(self, 0x14) = At<void*>(self, 0x10);
            At<void*>(self, 0x10) = table[index];
        } else {
            At<void*>(self, 0x10) = table[index];
            At<void*>(self, 0x14) = table[index + 1];
        }

        At<int>(self, 0x20) = index;

        void* const nearer = table[index];
        At<float>(self, 0x28) =
            Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / At<float>(nearer, 0x48);
        At<int>(self, 0x30) = At<int>(nearer, 0x50);

        void* const further = table[index + 1];
        At<float>(self, 0x2c) =
            Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / At<float>(further, 0x48);
        At<int>(self, 0x34) = At<int>(further, 0x50);
    }

    const float previous = At<float>(self, 0x38);
    const long double rate =
        (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - fraction) / At<float>(self, 0x28) +
        Wide(fraction) / At<float>(self, 0x2c);
    At<float>(self, 0x38) = rate;

    At<float>(self, 0x40) =
        (At<float>(self, 0x3c) + Wide(At<float>(self, 0x40))) / rate *
            previous -
        At<float>(self, 0x3c);
}

// ---------------------------------------------------------------------------
// 14. Small readers and releasers around the same tables
// ---------------------------------------------------------------------------

// 0x00494930. Three sixteen-bit fields opened out into the first three
// components of a rotation, the first of them shifted down a bit and taken
// against its own scale, and then the fourth component put back by
// 0x004948C0 with the sign the lowest bit of the first field asks for.
void NFS_THISCALL UnpackPackedRotation_494930(const void* self, float* result) {
    result[0] = (At<unsigned short>(self, 0x00) >> 1) *
                    Wide(Constant(NFS_AT_INT(sharedFloat0p00006103702))) -
                Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    result[1] = At<unsigned short>(self, 0x02) * Wide(Constant(NFS_AT_INT(sharedFloat0p000030518044))) -
                Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    result[2] = At<unsigned short>(self, 0x04) * Wide(Constant(NFS_AT_INT(sharedFloat0p000030518044))) -
                Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    nfs::math::RestoreQuaternionScalar(At<unsigned char>(self, 0x00) & 1,
                                       result);
}

// 0x00492D40. The upper three-by-three of a four-wide matrix copied out into
// nine words on the stack and turned into a rotation, and the last row copied
// straight through. The nine copies are word copies in the original, not
// loads and stores of a float, and they are written that way here.
void NFS_THISCALL SplitMatrixIntoRotation_492d40(const void* self,
                                                 float* rotation, int* place) {
    int rows[9];
    rows[0] = At<int>(self, 0x00);
    rows[1] = At<int>(self, 0x04);
    rows[2] = At<int>(self, 0x08);
    rows[3] = At<int>(self, 0x10);
    rows[4] = At<int>(self, 0x14);
    rows[5] = At<int>(self, 0x18);
    rows[6] = At<int>(self, 0x20);
    rows[7] = At<int>(self, 0x24);
    rows[8] = At<int>(self, 0x28);

    nfs::math::MatrixToQuaternion<3u, false>(
        reinterpret_cast<const float*>(rows), rotation);

    place[0] = At<int>(self, 0x30);
    place[1] = At<int>(self, 0x34);
    place[2] = At<int>(self, 0x38);
    place[3] = At<int>(self, 0x3c);
}

// ---------------------------------------------------------------------------
// 18. The inverse of a four-by-four
// ---------------------------------------------------------------------------

// 0x00493B00. The adjugate over the determinant, sixteen cofactors expanded
// by hand. The determinant comes from 0x004939D0 and is also the answer: the
// original leaves it on the stack top on every path, including the one where
// it is too near nought to divide by and nothing is written at all.
//
// Every element is read into a place of its own before the first product, so
// the original tolerates being called with the answer on top of its argument;
// the sixteen reads at the head here are that, not a convenience.
//
// The nine working values are floats in the original's frame, and four of
// them are used at full stack width once -- right where they are stored --
// and reloaded as floats everywhere after. Those four are named twice below
// for that reason.
float InvertMatrixFour_493b00(const void* matrix, float* result) {
    // Wide, and both guards below read it wide: the original compares the
    // stack top the call left behind -- `fcom` at 0x00493B0E and again at
    // 0x00493B1B -- without storing it anywhere first.
    const long double determinant = nfs::math::MatrixDeterminant(matrix);

    if (determinant < Constant(NFS_AT_INT(rdata_00895450)) &&
        determinant > Constant(NFS_AT_INT(sharedFloatNegative1eMinus5))) {
        return determinant;
    }

    const long double inverse = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / determinant;

    const float m00 = At<float>(matrix, 0x00);
    const float m01 = At<float>(matrix, 0x04);
    const float m02 = At<float>(matrix, 0x08);
    const float m03 = At<float>(matrix, 0x0c);
    const float m10 = At<float>(matrix, 0x10);
    const float m11 = At<float>(matrix, 0x14);
    const float m12 = At<float>(matrix, 0x18);
    const float m13 = At<float>(matrix, 0x1c);
    const float m20 = At<float>(matrix, 0x20);
    const float m21 = At<float>(matrix, 0x24);
    const float m22 = At<float>(matrix, 0x28);
    const float m23 = At<float>(matrix, 0x2c);
    const float m30 = At<float>(matrix, 0x30);
    const float m31 = At<float>(matrix, 0x34);
    const float m32 = At<float>(matrix, 0x38);
    const float m33 = At<float>(matrix, 0x3c);

    // Minors of the last two rows against the third.
    const float aa = Wide(m33) * m22 - Wide(m23) * m32;
    const float ab = Wide(m13) * m32;
    const float ac = Wide(m33) * m12;
    const float ad = Wide(ab) - ac;
    const long double aeWide = Wide(m23) * m12 - Wide(m13) * m22;
    const float ae = aeWide;

    result[0] = ((aeWide * m31 + Wide(ad) * m21) + Wide(aa) * m11) * inverse;

    const float af = Wide(m03) * m32 - Wide(m33) * m02;
    const float ag = Wide(m23) * m02;
    const float ah = Wide(m03) * m22;
    const long double aiWide = Wide(ag) - ah;
    const float ai = aiWide;

    result[1] =
        -((aiWide * m31 + Wide(af) * m21) + Wide(aa) * m01) * inverse;

    const float aj = Wide(ac) - ab;
    const long double akWide = Wide(m13) * m02 - Wide(m03) * m12;
    const float ak = akWide;

    result[2] = ((akWide * m31 + Wide(aj) * m01) + Wide(af) * m11) * inverse;

    const long double alWide = Wide(ah) - ag;
    const float al = alWide;

    result[3] =
        -((alWide * m11 + Wide(ak) * m21) + Wide(ae) * m01) * inverse;

    result[4] =
        -((Wide(ae) * m30 + Wide(ad) * m20) + Wide(aa) * m10) * inverse;
    result[5] =
        ((Wide(ai) * m30 + Wide(af) * m20) + Wide(aa) * m00) * inverse;
    result[6] =
        -((Wide(ak) * m30 + Wide(aj) * m00) + Wide(af) * m10) * inverse;
    result[7] =
        ((Wide(al) * m10 + Wide(ak) * m20) + Wide(ae) * m00) * inverse;

    // Minors of the last two rows against the second.
    const float ba = Wide(m33) * m21 - Wide(m23) * m31;
    const float bb = Wide(m13) * m31;
    const float bc = Wide(m33) * m11;
    const float bd = Wide(m23) * m11 - Wide(m13) * m21;

    result[8] = (((Wide(bb) - bc) * m20 + Wide(bd) * m30) + Wide(ba) * m10) *
                inverse;

    const float be = Wide(m03) * m31 - Wide(m33) * m01;
    const float bf = Wide(m23) * m01;
    const float bg = Wide(m03) * m21;

    result[9] = -(((Wide(bf) - bg) * m30 + Wide(be) * m20) + Wide(ba) * m00) *
                inverse;

    const float bh = Wide(m13) * m01 - Wide(m03) * m11;

    result[10] = (((Wide(bc) - bb) * m00 + Wide(bh) * m30) + Wide(be) * m10) *
                 inverse;
    result[11] = -(((Wide(bg) - bf) * m10 + Wide(bh) * m20) + Wide(bd) * m00) *
                 inverse;

    // Minors of the middle two rows against the second.
    const float ca = Wide(m32) * m21 - Wide(m22) * m31;
    const float cb = Wide(m12) * m31;
    const float cc = Wide(m32) * m11;
    const float cd = Wide(m22) * m11 - Wide(m12) * m21;

    result[12] = -(((Wide(cb) - cc) * m20 + Wide(cd) * m30) + Wide(ca) * m10) *
                 inverse;

    const float ce = Wide(m02) * m31 - Wide(m32) * m01;
    const float cf = Wide(m22) * m01;
    const float cg = Wide(m02) * m21;

    result[13] = (((Wide(cf) - cg) * m30 + Wide(ce) * m20) + Wide(ca) * m00) *
                 inverse;

    const float ch = Wide(m12) * m01 - Wide(m02) * m11;

    result[14] = -(((Wide(cc) - cb) * m00 + Wide(ch) * m30) + Wide(ce) * m10) *
                 inverse;
    result[15] = (((Wide(cg) - cf) * m10 + Wide(ch) * m20) + Wide(cd) * m00) *
                 inverse;

    return determinant;
}

}  // namespace nfs::sweep39

NFS_BIND_CODE(0x0049a7f0, nfs::sweep39::WrapBetween_49a7f0);
NFS_DIAGNOSTIC_CODE(0x0049a7f0, nfs::sweep39::WrapBetween_49a7f0);
NFS_BIND_CODE(0x0049c670, nfs::sweep39::WrapBetween_49a7f0);
NFS_DIAGNOSTIC_CODE(0x0049c670, nfs::sweep39::WrapBetween_49a7f0);
NFS_BIND_CODE(0x0049a870, nfs::sweep39::WrapCountBetween_49a870);
NFS_DIAGNOSTIC_CODE(0x0049a870, nfs::sweep39::WrapCountBetween_49a870);
NFS_BIND_CODE(0x0049c4c0, nfs::sweep39::WrapCountBetween_49a870);
NFS_DIAGNOSTIC_CODE(0x0049c4c0, nfs::sweep39::WrapCountBetween_49a870);
NFS_BIND_CODE(0x00499c20, nfs::sweep39::BlendTrackQuaternionAndTail_499c20);
NFS_DIAGNOSTIC_CODE(0x00499c20, nfs::sweep39::BlendTrackQuaternionAndTail_499c20);
NFS_BIND_CODE(0x0049c290, nfs::sweep39::SeekTableSpan_49c290);
NFS_DIAGNOSTIC_CODE(0x0049c290, nfs::sweep39::SeekTableSpan_49c290);
NFS_BIND_CODE(0x00494930, nfs::sweep39::UnpackPackedRotation_494930);
NFS_DIAGNOSTIC_CODE(0x00494930, nfs::sweep39::UnpackPackedRotation_494930);
NFS_BIND_CODE(0x00492d40, nfs::sweep39::SplitMatrixIntoRotation_492d40);
NFS_DIAGNOSTIC_CODE(0x00492d40, nfs::sweep39::SplitMatrixIntoRotation_492d40);
NFS_BIND_CODE(0x00493b00, nfs::sweep39::InvertMatrixFour_493b00);
NFS_DIAGNOSTIC_CODE(0x00493b00, nfs::sweep39::InvertMatrixFour_493b00);

#endif
