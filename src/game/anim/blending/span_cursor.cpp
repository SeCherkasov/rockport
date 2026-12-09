#include "game/anim/blending/span_cursor.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/vectors/vector_operations.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstring>
#include "game/math/precision_arithmetic.h"
namespace nfs::anim { namespace {
template<class T> T& At(void* p,unsigned o){return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+o);}
template<class T> const T& At(const void* p,unsigned o){return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(p)+o);}
template<class Real>struct SpanAlgorithm {
static Real Wide(float x){return x;}
static math::Calculation Wrap(float value,float low,float high) {
 const Real span=Real(high)-Real(low);
 if(value<low){const Real distance=Real(low)-Real(value);const int spans=math::IntegerConversion::ToInt32(distance/span);return Real(high)-(distance-Real(spans)*span);}
 if(value>high){const Real distance=Real(value)-Real(high);const int spans=math::IntegerConversion::ToInt32(distance/span);return Real(low)+(distance-Real(spans)*span);}
 return value;
}
static int Count(float value,float low,float high){const Real span=Real(high)-Real(low);
 if(value<low)return math::IntegerConversion::ToInt32((Real(low)-Real(value))/span);
 if(value>high)return int(unsigned(math::IntegerConversion::ToInt32((Real(value)-Real(high))/span))+1u);
 return 0;
}
static void Seek(SpanCursor& state,float where){
 int index=math::IntegerConversion::ToInt32FromFloat(where);if(index<0)index=0;if(index>=state.count-1)index=state.count-2;
 const float fraction=Real(where)-Real(index);state.fraction=fraction;
 if(index!=state.index){
  if(index==state.index+1){state.nearer=state.further;state.further=state.entries+index+1;}
  else if(index==state.index-1){state.further=state.nearer;state.nearer=state.entries+index;}
  else {state.nearer=state.entries+index;state.further=state.entries+index+1;}
  state.index=index;
  state.firstReciprocal=Real(1)/Real(At<float>(state.entries[index].scalarRecord,0x48));state.firstCount=At<unsigned>(state.entries[index].scalarRecord,0x50);
  state.secondReciprocal=Real(1)/Real(At<float>(state.entries[index+1].scalarRecord,0x48));state.secondCount=At<unsigned>(state.entries[index+1].scalarRecord,0x50);
 }
 const float previous=state.rate;const Real rate=(Real(1)-Real(fraction))/Real(state.firstReciprocal)+Real(fraction)/Real(state.secondReciprocal);state.rate=rate;
 state.localTimeOffset=(Real(state.time)+Real(state.localTimeOffset))/rate*Real(previous)-Real(state.time);
}
static void Blend(int count,float amount,const void* first,const void* second,void* result,const unsigned* mask){
 for(int index=0;index<count;++index){if(mask && !(mask[index>>5]&(1u<<(unsigned(index)&31))))continue;const unsigned step=48u*unsigned(index);
 math::BlendFourAndNormalize(amount,&At<float>(first,step+16),&At<float>(second,step+16),&At<float>(result,step+16));
 for(unsigned axis=0;axis<3;++axis){const unsigned offset=step+32+axis*4;auto round=[](math::Calculation x){return math::RoundCalculation<Real>(x);};
 const math::Calculation a=At<float>(first,offset),b=At<float>(second,offset);
 At<float>(result,offset)=round(round(round(b-a)*amount)+a);}
 }
}
static math::Calculation Invert(const void* matrix, float* result) {
    // Wide, and both guards below read it wide: the original compares the
    // stack top the call left behind -- `fcom` at 0x00493B0E and again at
    // 0x00493B1B -- without storing it anywhere first.
    const Real determinant = static_cast<Real>(math::MatrixDeterminant(matrix));

    if (determinant < 0.00001f &&
        determinant > -0.00001f) {
        return determinant;
    }

    const Real inverse = 1.0f / determinant;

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
    const Real aeWide = Wide(m23) * m12 - Wide(m13) * m22;
    const float ae = aeWide;

    result[0] = ((aeWide * m31 + Wide(ad) * m21) + Wide(aa) * m11) * inverse;

    const float af = Wide(m03) * m32 - Wide(m33) * m02;
    const float ag = Wide(m23) * m02;
    const float ah = Wide(m03) * m22;
    const Real aiWide = Wide(ag) - ah;
    const float ai = aiWide;

    result[1] =
        -((aiWide * m31 + Wide(af) * m21) + Wide(aa) * m01) * inverse;

    const float aj = Wide(ac) - ab;
    const Real akWide = Wide(m13) * m02 - Wide(m03) * m12;
    const float ak = akWide;

    result[2] = ((akWide * m31 + Wide(aj) * m01) + Wide(af) * m11) * inverse;

    const Real alWide = Wide(ah) - ag;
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


};
}
math::Calculation WideWrapBetween(float v,float l,float h){return math::WithPrecision([&]<class Real>(){return SpanAlgorithm<Real>::Wrap(v,l,h);});}
float WrapBetween(float v,float l,float h){return WideWrapBetween(v,l,h);}
int WrapCountBetween(float v,float l,float h){return math::WithPrecision([&]<class Real>(){return SpanAlgorithm<Real>::Count(v,l,h);});}
void SeekTableSpan(SpanCursor& s,float v){math::WithPrecision([&]<class Real>(){SpanAlgorithm<Real>::Seek(s,v);});}
void BlendTrackQuaternionAndTail(int n,float a,const void*f,const void*s,void*r,const unsigned*m){math::WithPrecision([&]<class Real>(){SpanAlgorithm<Real>::Blend(n,a,f,s,r,m);});}
void UnpackPackedRotation(const void* source,float* result){math::WithPrecision([&]<class Real>(){result[0]=Real(At<unsigned short>(source,0)>>1)*(2.0f/32767.0f)-Real(1);result[1]=Real(At<unsigned short>(source,2))*(2.0f/65535.0f)-Real(1);result[2]=Real(At<unsigned short>(source,4))*(2.0f/65535.0f)-Real(1);math::RestoreQuaternionScalar(At<unsigned char>(source,0)&1,result);});}
void SplitMatrixIntoRotation(const void* source,float* rotation,int* place){unsigned rows[9];for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)std::memcpy(rows+r*3+c,static_cast<const unsigned char*>(source)+r*16+c*4,4);math::MatrixToQuaternion<3u,false>(reinterpret_cast<const float*>(rows),rotation);std::memcpy(place,static_cast<const unsigned char*>(source)+48,16);}
math::Calculation InvertMatrixFour(const void* source,float* result){return math::WithPrecision([&]<class Real>(){return SpanAlgorithm<Real>::Invert(source,result);});}
}
