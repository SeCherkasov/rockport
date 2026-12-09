#include "game/render/lighting/material_constants.h"
#include "game/render/lighting/lighting_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render/scene_inputs.h"
#include <xmmintrin.h>
namespace nfs::render {
namespace {
using namespace lighting_detail;
struct Vectors {float diffuseMinimum[4],diffuseRange[4],specularMinimum[4],specularRange[4],environmentMinimum[4],environmentRange[4];};
template<bool Multiply> __attribute__((target("sse"))) unsigned SseBits(unsigned a,unsigned b) {
    __m128 left=_mm_load_ss(reinterpret_cast<const float*>(&a));
    const __m128 right=_mm_load_ss(reinterpret_cast<const float*>(&b));
    unsigned result;
    if constexpr(Multiply) asm volatile("mulss %1,%0":"+x"(left):"x"(right));
    else asm volatile("subss %1,%0":"+x"(left):"x"(right));
    _mm_store_ss(reinterpret_cast<float*>(&result),left);
    return result;
}
template<class A,class B>float SseMultiply(A&& a,B&& b) {return std::bit_cast<float>(SseBits<true>(Bits(a),Bits(b)));}
template<class A,class B>float SseSubtract(A&& a,B&& b) {return std::bit_cast<float>(SseBits<false>(Bits(a),Bits(b)));}
void Alpha(float& value,unsigned bits) {*reinterpret_cast<Word*>(&value)=bits;}
}
void MaterialConstants::Apply(const MaterialLightingParameters& p,unsigned flags,MaterialLightingRuntime& r) {
    math::WithPrecision([&]<class Real>() {
        using Op=Arithmetic<Real>;
        auto first=r.shader(r.context);
        const int initialFormat=first.format;
        const bool xbox=(initialFormat==4||initialFormat==26||initialFormat==2)&&r.xboxProfile(r.context);
        Vectors v;
        const volatile int* ownerFormat=&first.format;
        const volatile unsigned char* ownerProgram=&first.usesShaderProgram;
        if(xbox) {
            for(unsigned i=0;i<3;++i) {
                v.diffuseMinimum[i]=SseMultiply(p.diffuseMinimumIntensity,p.diffuseMinimumColour[i]);
                v.diffuseRange[i]=SseSubtract(SseMultiply(p.diffuseRangeIntensity,p.diffuseRangeColour[i]),v.diffuseMinimum[i]);
            }
            Alpha(v.diffuseMinimum[3],p.diffuseAlphaWord);
            v.diffuseRange[3]=SseSubtract(p.diffuseAlphaEnd,v.diffuseMinimum[3]);
            if(initialFormat!=2) {
                const float sky=*r.skyIntensity(r.context);
                for(unsigned i=0;i<3;++i) {
                    v.environmentMinimum[i]=SseMultiply(SseMultiply(p.environmentMinimumIntensity,p.environmentMinimumColour[i]),0.5f);
                    v.environmentRange[i]=SseSubtract(SseMultiply(SseMultiply(p.environmentRangeIntensity,p.environmentRangeColour[i]),0.5f),v.environmentMinimum[i]);
                    v.specularMinimum[i]=SseMultiply(SseMultiply(p.specularMinimumIntensity,p.specularMinimumColour[i]),sky);
                    v.specularRange[i]=SseSubtract(SseMultiply(SseMultiply(p.specularRangeIntensity,p.specularRangeColour[i]),sky),v.specularMinimum[i]);
                }
                v.environmentMinimum[3]=v.environmentRange[3]=v.specularMinimum[3]=v.specularRange[3]=0;
            }
        } else {
            for(unsigned i=0;i<3;++i)
                v.diffuseMinimum[i]=math::StoreCalculation32(Op::MultiplyMemory(Load(p.diffuseMinimumColour[i]),p.diffuseMinimumIntensity));
            Alpha(v.diffuseMinimum[3],p.diffuseAlphaWord);
            for(unsigned i=0;i<3;++i)
                v.diffuseRange[i]=math::StoreCalculation32(Op::SubtractMemory(Op::MultiplyMemory(Load(p.diffuseRangeColour[i]),p.diffuseRangeIntensity),v.diffuseMinimum[i]));
            v.diffuseRange[3]=math::StoreCalculation32(Op::Multiply(Op::SubtractMemory(Load(p.diffuseAlphaEnd),v.diffuseMinimum[3]),0.25));
            const Value unit=Load(*r.skyIntensity(r.context));
            auto live=r.shader(r.context);
            // Keep the owner selected here while shader parameter publications
            // below resolve their own current owner after every callback.
            ownerFormat=&live.format;ownerProgram=&live.usesShaderProgram;
            const Value spread=Op::MultiplyMemory(unit,p.specularMinimumIntensity);
            const float step=math::StoreCalculation32(Op::MultiplyMemory(unit,p.specularRangeIntensity));
            v.specularMinimum[3]=v.specularRange[3]=0;
            for(unsigned i=0;i<3;++i)
                v.specularMinimum[i]=math::StoreCalculation32(Op::MultiplyMemory(spread,p.specularMinimumColour[i]));
            for(unsigned i=0;i<3;++i)
                v.specularRange[i]=math::StoreCalculation32(Op::SubtractMemory(Op::MultiplyMemory(Load(step),p.specularRangeColour[i]),v.specularMinimum[i]));
            const Value share=*ownerProgram!=0?1:0.5;
            v.environmentMinimum[3]=v.environmentRange[3]=0;
            for(unsigned i=0;i<3;++i)
                v.environmentMinimum[i]=math::StoreCalculation32(Op::Multiply(Op::MultiplyMemory(Load(p.environmentMinimumColour[i]),p.environmentMinimumIntensity),share));
            for(unsigned i=0;i<3;++i)
                v.environmentRange[i]=math::StoreCalculation32(Op::SubtractMemory(Op::Multiply(Op::MultiplyMemory(Load(p.environmentRangeColour[i]),p.environmentRangeIntensity),share),v.environmentMinimum[i]));
            if((flags&0x100u)!=0&&r.diffuseOverride(r.context)&&(flags&0x80u)==0)
                for(unsigned i=0;i<4;++i) v.diffuseMinimum[i]=v.diffuseRange[i]=v.specularMinimum[i]=v.specularRange[i]=0;
        }
        const int mode=*ownerFormat;
        if(mode==4&&*ownerProgram==0) {
            platform::render::SurfaceLighting material;
            for(unsigned i=0;i<3;++i) {
                material.diffuse[i]=math::StoreCalculation32(Op::AddMemory(Op::Multiply(Load(v.diffuseRange[i]),0.5),v.diffuseMinimum[i]));
                material.specular[i]=math::StoreCalculation32(Op::AddMemory(Op::Multiply(Load(v.specularRange[i]),0.5),v.specularMinimum[i]));
                material.ambient[i]=1;material.emissive[i]=0;
            }
            material.diffuse[3]=material.specular[3]=material.ambient[3]=material.emissive[3]=1;
            float environment[3];
            for(unsigned i=0;i<3;++i)
                environment[i]=math::StoreCalculation32(Op::AddMemory(Op::Multiply(Load(v.environmentRange[i]),0.25),v.environmentMinimum[i]));
            const Value stretched=Op::MultiplyMemory(Load(r.spanScale),p.specularPower);
            float span=math::StoreCalculation32(stretched);
            if(stretched<Load(0x1.99999ap-4f)) span=0x1.99999ap-4f;
            else if(span>20) span=20;
            material.power=span;
            r.surface(r.context,material);
            const Value alpha=Op::Multiply(Op::AddMemory(Load(v.diffuseRange[3]),v.diffuseMinimum[3]),128);
            unsigned colour=unsigned(math::IntegerConversion::ToInt32(alpha));
            for(int i=2;i>=0;--i) colour=(colour<<8)|unsigned(math::IntegerConversion::ToInt32(Op::Multiply(Load(environment[i]),255)));
            r.tint(r.context,colour);
        } else if(mode==4||mode==2||(mode==26&&r.xboxProfile(r.context))) {
            using P=MaterialLightingParameter;
            r.vector(r.context,P::DiffuseMinimum,v.diffuseMinimum);
            r.vector(r.context,P::DiffuseRange,v.diffuseRange);
            auto live=r.shader(r.context);
            if(live.format!=4&&!(live.format==26&&r.xboxProfile(r.context))) return;
            r.vector(r.context,P::SpecularMinimum,v.specularMinimum);
            r.vector(r.context,P::SpecularRange,v.specularRange);
            r.vector(r.context,P::EnvironmentMinimum,v.environmentMinimum);
            r.vector(r.context,P::EnvironmentRange,v.environmentRange);
            if(r.xboxProfile(r.context)) {
                r.scalar(r.context,P::SpecularPower,p.specularPower);
                r.scalar(r.context,P::EnvironmentPower,p.environmentPower);
            } else {
                r.scalar(r.context,P::SpecularPower,math::StoreCalculation32(Op::MultiplyMemory(Load(r.specularPowerScale),p.specularPower)));
                r.scalar(r.context,P::EnvironmentPower,math::StoreCalculation32(Op::MultiplyMemory(Load(r.environmentPowerScale),p.environmentPower)));
            }
        }
    });
}
} // namespace nfs::render
