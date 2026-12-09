#include "game/math/native_exponent.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/native_transcendentals.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include <bit>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <type_traits>
#include <algorithm>

namespace nfs::math {
namespace {
template<class T> T Read(const void* base, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(base) + offset, sizeof value);
    return value;
}
template<class T> void Write(void* base, unsigned offset, T value) {
    std::memcpy(static_cast<unsigned char*>(base) + offset, &value, sizeof value);
}
template<class Real> Real F(const void* base, unsigned offset) { return Read<float>(base, offset); }
template<class Real> float Narrow(Real value) { volatile float slot = static_cast<float>(value); return slot; }
template<class Real> void FloatStore(void* base, unsigned offset, Real value) { Write(base,offset,Narrow(value)); }
template<class Real> Real Root(Real value) {
#if defined(__x86_64__)
    return std::sqrt(value);
#else
    return ::nfs::SquareRoot(value);
#endif
}
template<class Real> Real Det0(const void* p,const void* t) {
    return (F<Real>(p,8)-F<Real>(t,24))*(F<Real>(t,0)-F<Real>(t,16))
         - (F<Real>(p,0)-F<Real>(t,16))*(F<Real>(t,8)-F<Real>(t,24));
}
template<class Real> Real Det1(const void* p,const void* t) {
    return (F<Real>(t,16)-F<Real>(t,32))*(F<Real>(p,8)-F<Real>(t,40))
         - (F<Real>(t,24)-F<Real>(t,40))*(F<Real>(p,0)-F<Real>(t,32));
}
template<class Real> Real Det2(const void* p,const void* t) {
    return (F<Real>(p,8)-F<Real>(t,8))*(F<Real>(t,32)-F<Real>(t,0))
         - (F<Real>(t,40)-F<Real>(t,8))*(F<Real>(p,0)-F<Real>(t,0));
}
}
// Scale by exact powers of two before the PC24 length graph. This retains
// x87's exponent range without premature binary32 square/reciprocal overflow.
// The final product is also performed on a normal mantissa before rescaling.
bool RescaledNormalization(float* result,const float* source,bool snapshot) {
    const float x=Read<float>(source,0),y=Read<float>(source,4),z=Read<float>(source,8);
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)) return false;
    const float maximum=std::max({std::fabs(x),std::fabs(y),std::fabs(z)});
    if(maximum==0 || (maximum>=0x1p-60f && maximum<=0x1p60f)) return false;
    int exponent;
    ::nfs::math::NativeFrexp(maximum,&exponent);
    const float sx=::nfs::math::NativeScalbn(x,-exponent),sy=::nfs::math::NativeScalbn(y,-exponent),sz=::nfs::math::NativeScalbn(z,-exponent);
    const float length=std::sqrt((sx*sx+sy*sy)+sz*sz);
    const float reciprocal=1.0f/length;
    const auto publish=[&](unsigned i,float component) {
        int partExponent;
        const float mantissa=::nfs::math::NativeFrexp(component,&partExponent);
        const float product=mantissa*reciprocal;
        FloatStore(result,i*4,::nfs::math::NativeScalbn(static_cast<double>(product),partExponent-exponent));
    };
    publish(0,x);
    publish(1,snapshot?y:Read<float>(source,4));
    publish(2,snapshot?z:Read<float>(source,8));
    return true;
}

// 762DE0/762E70: zero belongs to both windings; unordered belongs to neither.
template<class Real> bool PointInsideWindingNegativeKernel(const float* p,const void* t) {
    return Det0<Real>(p,t)<=0 && Det1<Real>(p,t)<=0 && Det2<Real>(p,t)<=0;
}
template<class Real> bool PointInsideWindingPositiveKernel(const float* p,const void* t) {
    return Det0<Real>(p,t)>=0 && Det1<Real>(p,t)>=0 && Det2<Real>(p,t)>=0;
}
template<class Real> bool PointInsideTriangleXZKernel(const void* p,const void* t) {
    if(Det0<Real>(p,t)<=0) return Det1<Real>(p,t)<=0 && Det2<Real>(p,t)<=0;
    // The other chain uses the same determinant with exchanged factors.
    return Det1<Real>(p,t)>=0 && Det2<Real>(p,t)>=0;
}
// 45F490: zero falls back to +X, but unordered enters the reciprocal path.
template<class Real> void NormaliseThreeKernel(float* result,const float* source) {
    unsigned selectedNaN=0;
    for(unsigned i=0;i<3;++i) {
        const unsigned bits=Read<unsigned>(source,i*4);
        if((bits&0x7fffffffu)>0x7f800000u) {
            const unsigned quiet=bits|0x400000u;
            selectedNaN=SelectLoadedFloatNaN(selectedNaN,quiet,quiet);
        }
    }
    using Accumulator=Calculation;
    const auto round=[](Accumulator value) {return RoundCalculation<Real>(value);};
    const Accumulator x=Read<float>(source,0),y=Read<float>(source,4),z=Read<float>(source,8);
    const auto xy=round(round(x*x)+round(y*y));
    const auto length=round(::nfs::SquareRoot(round(xy+round(z*z))));
    if(length==0) {Write(result,0,0x3f800000u);Write(result,4,0u);Write(result,8,0u);return;}
    const auto factor=round(1/length);
    const auto rawZ=Read<std::uint32_t>(source,8);
    const Accumulator heldY=Read<float>(source,4);
    Write(result,0,StoreCalculation32(round(factor*Read<float>(source,0))));
    Write(result,4,StoreCalculation32(round(heldY*factor)));
    Write(result,8,StoreCalculation32(round(Accumulator(std::bit_cast<float>(rawZ))*factor)));
    // All three register products retain the largest quiet payload from the
    // length graph; native SSE operand preference must not choose the first.
    if(selectedNaN!=0) for(unsigned i=0;i<3;++i) Write(result,i*4,selectedNaN);
}
// 5C67F0: strictly positive root normalizes; the fallback copies raw words.
template<class Real> float* NormaliseThreeOrCopyKernel(const float* source,float* result) {
    if constexpr(std::is_same_v<Real,float>) if(RescaledNormalization(result,source,false)) return result;
    const Real length=Root<Real>((F<Real>(source,0)*F<Real>(source,0)+F<Real>(source,4)*F<Real>(source,4))+F<Real>(source,8)*F<Real>(source,8));
    if(length>0) {
        const Real factor=Real{1}/length;
        FloatStore(result,0,factor*F<Real>(source,0));
        FloatStore(result,4,factor*F<Real>(source,4));
        FloatStore(result,8,factor*F<Real>(source,8));
    } else {
        for(unsigned i=0;i<12;i+=4) Write(result,i,Read<std::uint32_t>(source,i));
    }
    return result;
}
// 4696C0: X product and Z difference round separately; Y product stays wide.
template<class Real> void LerpThreeKernel(float* result,const float* from,const float* to,float fraction) {
    const Real dx=F<Real>(to,0)-F<Real>(from,0);
    const Real dy=F<Real>(to,4)-F<Real>(from,4);
    const float z=Read<float>(from,8);
    const float dz=Narrow(F<Real>(to,8)-F<Real>(from,8));
    const float px=Narrow(dx*fraction);
    const Real py=dy*fraction;
    const Real pz=Real{dz}*fraction;
    const Real y=F<Real>(from,4);
    const Real x=Real{px}+F<Real>(from,0);
    FloatStore(result,0,x);
    FloatStore(result,4,y+py);
    FloatStore(result,8,Real{z}+pz);
}
// 46BC80: do not simplify reciprocal*span back to one.
template<class Real> void PublishSlopeIfSteepKernel(void* self,float limit) {
    if constexpr(std::is_same_v<Real,float>) {
        const float span=Read<float>(self,0x24);
        if(std::isfinite(span) && span!=0 && (std::fabs(span)<0x1p-40f || std::fabs(span)>0x1p40f))
            return PublishSlopeIfSteepKernel<double>(self,limit);
    }
    const Real inverse=Real{1}/F<Real>(self,0x24);
    const Real unit=inverse*F<Real>(self,0x24);
    const Real slope=(((unit*F<Real>(self,0x10)*Real{3})+(F<Real>(self,0x14)+F<Real>(self,0x14)))*unit+F<Real>(self,0x18))*inverse;
    const Real absolute=slope<0 ? -slope:slope;
    if(absolute>limit) FloatStore(self,0xc,(absolute/slope)*limit*F<Real>(self,0x24));
}
// 4693F0: snapshot all selected components before publishing X/Y/Z.
template<class Real> void ClampVectorInPlaceKernel(float* value,const float* low,const float* high) {
    Real selected[3];
    for(unsigned i=0;i<3;++i) {
        const Real lo=F<Real>(low,i*4),v=F<Real>(value,i*4);
        selected[i]=v>lo ? v:lo;
        const Real hi=F<Real>(high,i*4);
        if(hi<selected[i]) selected[i]=hi;
    }
    for(unsigned i=0;i<3;++i) FloatStore(value,i*4,selected[i]);
}
// 499990: the three squared lengths round before comparison.
template<class Real> void PickLongestRowXZKernel(const void* rows,void* result,void* which) {
    const Real x=F<Real>(rows,0),z=F<Real>(rows,8),mx=F<Real>(rows,16),mz=F<Real>(rows,24),lx=F<Real>(rows,32),lz=F<Real>(rows,40);
    const float a=Narrow(z*z+x*x),b=Narrow(mz*mz+mx*mx),c=Narrow(lz*lz+lx*lx);
    unsigned row=a>=b && a>=c ? 0 : (b>=a && b>=c ? 1:2);
    Write(which,0,static_cast<int>(row));
    FloatStore(result,0,row==0?x:(row==1?mx:lx));
    Write(result,4,0u);
    if(row==0) FloatStore(result,8,z);
    else Write(result,8,Read<std::uint32_t>(rows,row*16+8));
    Write(result,12,0x3f800000u);
}
// 762530: signed I16 triples in eight-byte records; preserve per-use base reads.
template<class Real> void ExpandShortTriplesFromBaseKernel(const void* self,unsigned index,const void* base,void* result) {
    const auto* records=static_cast<const unsigned char*>(self)+static_cast<std::size_t>(index)*8;
    for(unsigned row=0;row<3;++row) {
        for(unsigned c=0;c<3;++c) {
            const Real word=Read<std::int16_t>(records,row*8+c*2);
            if(c==2 && row<2) Write(result,row*16+12,0u);
            FloatStore(result,row*16+c*4,word*Real{1.0/128.0}+F<Real>(base,c*4));
        }
    }
    Write(result,44,Read<std::uint16_t>(records,22));
}
// 6BE800: high products round to F32 before their comparison/addition.
template<class Real> void TransformBoundsInPlaceKernel(const void* frame,void* lowest,void* highest) {
    Real lo[3]={F<Real>(frame,48),F<Real>(frame,52),F<Real>(frame,56)};
    Real hi[3]={F<Real>(frame,48),F<Real>(frame,52),F<Real>(frame,56)};
    for(unsigned row=0;row<3;++row) for(unsigned c=0;c<3;++c) {
        const Real first=F<Real>(lowest,row*4)*F<Real>(frame,row*16+c*4);
        const float second=Narrow(F<Real>(highest,row*4)*F<Real>(frame,row*16+c*4));
        // JP chooses the rounded high product for the low bound on unordered.
        if(first<second) {lo[c]+=first;hi[c]+=second;}
        else {lo[c]+=second;hi[c]+=first;}
    }
    for(unsigned c=0;c<3;++c) FloatStore(lowest,c*4,lo[c]);
    for(unsigned c=0;c<3;++c) FloatStore(highest,c*4,hi[c]);
}

// Transcribed from the existing asm, reviewed instruction/status sequence.
template<class Real> void ClampCurveEndsKernel(void* self, float limit) {
    if constexpr(std::is_same_v<Real,float>) {
        const float span=Read<float>(self,0x24);
        if(std::isfinite(span) && span!=0 && (std::fabs(span)<0x1p-40f || std::fabs(span)>0x1p40f))
            return ClampCurveEndsKernel<double>(self,limit);
    }
    const Real inverse = Real{1} / Read<float>(self,0x24);
    const float doubled = Narrow(Real{Read<float>(self,0x14)} + Read<float>(self,0x14));
    const Real leadingWide = (((Real{0} * inverse) * Read<float>(self,0x10) * Real{6} + doubled) * inverse) * inverse;
    float leading = Narrow(leadingWide);
    Real magnitude = leadingWide;
    if (magnitude < 0) magnitude = -magnitude;
    const float leadingMagnitude = Narrow(magnitude);
    const Real trailing = (((inverse * Read<float>(self,0x24)) * Read<float>(self,0x10) * Real{6} + doubled) * inverse) * inverse;
    Real trailingMagnitude = trailing;
    if (trailingMagnitude < 0) trailingMagnitude = -trailingMagnitude;
    bool held = false;
    if (leadingMagnitude > limit) {
        // abs(leading)/leading, NOT leading/abs(leading).
        leading = Narrow((Real{leadingMagnitude} / leading) * limit);
        held = true;
    }
    Real resolved;
    if (trailingMagnitude > limit) resolved = (trailing / trailingMagnitude) * limit;
    else if (held) resolved = trailing;
    else return;
    const Real extent = Read<float>(self,0x24);
#if defined(__x86_64__)
    if constexpr(std::is_same_v<Real,double>) {
        if(::nfs::platform::CurrentPrecision()==::nfs::platform::NativeFpPrecision::Single) {
            // The extreme-span branch evaluates the slope with binary64's
            // exponent range. Rebuild the coefficients with ordinary PC24
            // arithmetic on a normal span mantissa, then restore its scale
            // only for the final F32 publication (including subnormal ties).
            int exponent;
            const float mantissa=::nfs::math::NativeFrexp(Read<float>(self,0x24),&exponent);
            const float square=mantissa*mantissa;
            const float scaled=leading*square;
            const float near=0.5f*scaled;
            const float difference=(square*static_cast<float>(resolved))-scaled;
            const float far=difference*std::bit_cast<float>(std::uint32_t{0x3e2aaaab});
            FloatStore(self,0x14,::nfs::math::NativeScalbn(static_cast<double>(near),exponent*2));
            FloatStore(self,0x10,::nfs::math::NativeScalbn(static_cast<double>(far),exponent*2));
            return;
        }
    }
#endif
    const Real squared = extent * extent;
    const Real scaledLeading = Real{leading} * squared;
    FloatStore(self,0x14,Real{0.5f} * scaledLeading);
    FloatStore(self,0x10,(squared * resolved - scaledLeading) * Real{std::bit_cast<float>(std::uint32_t{0x3e2aaaab})});
}

template<class Real> bool IntersectSegmentsXZKernel(const void* first, const void* second, void* result) {
    if constexpr(std::is_same_v<Real,float>) {
        for(const void* segment:{first,second}) for(unsigned offset:{0u,8u,16u,24u}) {
            const float component=Read<float>(segment,offset);
            if(std::isfinite(component) && std::fabs(component)>0x1p60f)
                return IntersectSegmentsXZKernel<double>(first,second,result);
        }
    }
    constexpr float negativeTolerance=-0.0001f,epsilon=0.0001f;
    const float x = Read<float>(first,0x00);
    const float z = Read<float>(first,0x08);
    const float dx = Narrow(Real{Read<float>(first,0x10)} - x);
    const float dz = Narrow(Real{Read<float>(first,0x18)} - z);
    const float otherX = Read<float>(second,0x00);
    const float otherZ = Read<float>(second,0x08);
    const float otherDx = Narrow(Real{Read<float>(second,0x10)} - otherX);
    const Real otherDzWide = Real{Read<float>(second,0x18)} - otherZ;
    const float otherDz = Narrow(otherDzWide);
    const float denominator = Narrow(otherDzWide * dx - Real{otherDx} * dz);
    // FUCOM denom, zero; test AH,0x44; JNP rejects equality alone, NaN continues.
    if (denominator == 0) return false;
    const float gapZ = Narrow(Real{z} - otherZ);
    const float gapX = Narrow(Real{x} - otherX);
    const Real firstWide = Real{gapZ} * otherDx - Real{gapX} * otherDz;
    const float firstParameter = Narrow(firstWide);
    const bool firstInside =
        (firstWide >= negativeTolerance && firstParameter <= denominator) ||
        (firstParameter <= epsilon && firstParameter >= denominator);
    if (!firstInside) return false;
    const Real secondParameter = Real{gapZ} * dx - Real{gapX} * dz;
    const bool secondInside =
        (secondParameter >= negativeTolerance && secondParameter <= denominator) ||
        (secondParameter <= epsilon && secondParameter >= denominator);
    if (!secondInside) return false;
    if (result) {
        const Real fraction = Real{firstParameter} / denominator;
        FloatStore(result,0x00,Real{dx} * fraction + x);
        // The original reads Y after publishing X, preserving partial overlap.
        const Real y = (Real{Read<float>(first,0x14)} - Read<float>(first,0x04)) * fraction + Read<float>(first,0x04);
        Write(result,0xc,0x3f800000u);
        FloatStore(result,4,y);
        FloatStore(result,8,fraction * dz + z);
    }
    return true;
}

template<class Real> bool SegmentsCrossKernel(float leadFirst, float acrossFirst, float stepLeadFirst,
                   float stepAcrossFirst, float leadSecond, float acrossSecond,
                   float stepLeadSecond, float stepAcrossSecond) {
    const Real acrossGap = acrossFirst - Real(acrossSecond);
    const Real leadGap = leadFirst - Real(leadSecond);

    // Both parameters go out narrow and are read back narrow: `fstp [esp+0x4]`
    // at 0x005C58D1 and `fstp [esp+0x8]` at 0x005C58E3.
    const float firstParameter =
        Narrow(acrossGap * stepLeadSecond - leadGap * stepAcrossSecond);
    const float secondParameter =
        Narrow(acrossGap * stepLeadFirst - leadGap * stepAcrossFirst);

    // The denominator is the one value the original keeps both ways: `fst`
    // (not `fstp`) at 0x005C58F9 narrows it into the frame and leaves the wide
    // copy in st(0). The wide copy answers exactly one question -- the test
    // against nought at 0x005C58FC -- and every test after that reads the
    // narrow one back, the sign test at 0x005C5951 included.
    const Real denominatorWide =
        stepLeadFirst * Real(stepAcrossSecond) -
        stepAcrossFirst * Real(stepLeadSecond);
    const float denominator = Narrow(denominatorWide);

    if (denominatorWide > Real{0}) {
        if (!(firstParameter >= Real{0})) { return false; }
        if (!(firstParameter <= denominator)) { return false; }
        if (!(secondParameter >= Real{0})) { return false; }
        return secondParameter <= denominator;
    }

    if (denominator < Real{0}) {
        if (!(firstParameter <= Real{0})) { return false; }
        if (!(firstParameter >= denominator)) { return false; }
        if (!(secondParameter <= Real{0})) { return false; }
        return secondParameter >= denominator;
    }

    if (stepAcrossFirst == Real{0}) {
        const Real firstEnd = leadFirst + Real(stepLeadFirst);
        const Real secondEnd = leadSecond + Real(stepLeadSecond);

        if (leadSecond >= leadFirst) {
            if (firstEnd >= leadSecond) { return true; }
        }
        if (!(secondEnd >= leadFirst)) { return false; }
        return secondEnd <= firstEnd;
    }

    const Real firstEnd = acrossFirst + Real(stepAcrossFirst);
    const Real secondEnd = acrossSecond + Real(stepAcrossSecond);

    if (acrossSecond >= acrossFirst) {
        if (firstEnd >= acrossSecond) { return true; }
    }
    if (!(secondEnd >= acrossFirst)) { return false; }
    return secondEnd <= firstEnd;
}

bool PointInsideWindingNegativeBody(const float* p,const void* t) {
    return WithPrecision([&]<class Real>() -> bool { return PointInsideWindingNegativeKernel<Real>(p,t); });
}
bool PointInsideWindingPositiveBody(const float* p,const void* t) {
    return WithPrecision([&]<class Real>() -> bool { return PointInsideWindingPositiveKernel<Real>(p,t); });
}
bool PointInsideTriangleXZBody(const void* p,const void* t) {
    return WithPrecision([&]<class Real>() -> bool { return PointInsideTriangleXZKernel<Real>(p,t); });
}
void NormaliseThreeBody(float* result,const float* source) {
    return WithPrecision([&]<class Real>() -> void { return NormaliseThreeKernel<Real>(result,source); });
}
float* NormaliseThreeOrCopyBody(const float* source,float* result) {
    return WithPrecision([&]<class Real>() -> float* { return NormaliseThreeOrCopyKernel<Real>(source,result); });
}
void LerpThreeBody(float* result,const float* from,const float* to,float fraction) {
    return WithPrecision([&]<class Real>() -> void { return LerpThreeKernel<Real>(result,from,to,fraction); });
}
void PublishSlopeIfSteepBody(void* self,float limit) {
    return WithPrecision([&]<class Real>() -> void { return PublishSlopeIfSteepKernel<Real>(self,limit); });
}
void ClampVectorInPlaceBody(float* value,const float* low,const float* high) {
    return WithPrecision([&]<class Real>() -> void { return ClampVectorInPlaceKernel<Real>(value,low,high); });
}
void ClampCurveEndsBody(void* self,float limit) {
    return WithPrecision([&]<class Real>() -> void { return ClampCurveEndsKernel<Real>(self,limit); });
}
void PickLongestRowXZBody(const void* rows,void* result,void* which) {
    return WithPrecision([&]<class Real>() -> void { return PickLongestRowXZKernel<Real>(rows,result,which); });
}
void ExpandShortTriplesFromBaseBody(const void* self,unsigned index,const void* base,void* result) {
    return WithPrecision([&]<class Real>() -> void { return ExpandShortTriplesFromBaseKernel<Real>(self,index,base,result); });
}
bool IntersectSegmentsXZBody(const void* first,const void* second,void* result) {
    return WithPrecision([&]<class Real>() -> bool { return IntersectSegmentsXZKernel<Real>(first,second,result); });
}
void TransformBoundsInPlaceBody(const void* frame,void* lowest,void* highest) {
    return WithPrecision([&]<class Real>() -> void { return TransformBoundsInPlaceKernel<Real>(frame,lowest,highest); });
}
bool SegmentsCrossBody(float leadFirst,float acrossFirst,float stepLeadFirst,float stepAcrossFirst,float leadSecond,float acrossSecond,float stepLeadSecond,float stepAcrossSecond) {
    return WithPrecision([&]<class Real>() -> bool { return SegmentsCrossKernel<Real>(leadFirst,acrossFirst,stepLeadFirst,stepAcrossFirst,leadSecond,acrossSecond,stepLeadSecond,stepAcrossSecond); });
}

#if defined(__x86_64__)
bool PointInsideWindingNegative(const float* p,const void* t) { return PointInsideWindingNegativeBody(p,t); }
bool PointInsideWindingPositive(const float* p,const void* t) { return PointInsideWindingPositiveBody(p,t); }
bool PointInsideTriangleXZ(const void* p,const void* t) { return PointInsideTriangleXZBody(p,t); }
void NormaliseThree(float* r,const float* s) { NormaliseThreeBody(r,s); }
float* NormaliseThreeOrCopy(const float* s,float* r) { return NormaliseThreeOrCopyBody(s,r); }
void LerpThree(float* r,const float* f,const float* t,float v) { LerpThreeBody(r,f,t,v); }
void PublishSlopeIfSteep(void* s,float v) { PublishSlopeIfSteepBody(s,v); }
void ClampVectorInPlace(float* v,const float* l,const float* h) { ClampVectorInPlaceBody(v,l,h); }
void ClampCurveEnds(void* s,float v) { ClampCurveEndsBody(s,v); }
void PickLongestRowXZ(const void* s,void* r,void* w) { PickLongestRowXZBody(s,r,w); }
void ExpandShortTriplesFromBase(const void* s,unsigned i,const void* b,void* r) { ExpandShortTriplesFromBaseBody(s,i,b,r); }
bool IntersectSegmentsXZ(const void* f,const void* s,void* r) { return IntersectSegmentsXZBody(f,s,r); }
void TransformBoundsInPlace(const void* f,void* l,void* h) { TransformBoundsInPlaceBody(f,l,h); }
bool SegmentsCross(float a,float b,float c,float d,float e,float f,float g,float h) { return SegmentsCrossBody(a,b,c,d,e,f,g,h); }
#endif
} // namespace nfs::math
