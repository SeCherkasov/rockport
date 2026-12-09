#include "game/render/lighting/directional_lights.h"
#include "game/render/lighting/lighting_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/scalar/fixedangle.h"
#include "game/math/native_transcendentals.h"
#include <cmath>
namespace nfs::math {
void SineAndCosineFromWord(void*,void*,unsigned short);
void* eInvertRotationMatrix(void*,const void*);
void* eMulVector(void*,const void*,const void*);
void* eMulVector3(void*,const void*,const void*);
void NormaliseThree(float*,const float*);
}
namespace nfs::render {
namespace {
using namespace lighting_detail;
void Put(void* output,unsigned value) {*static_cast<Word*>(output)=value;}
template<class Real> void Spherical(float* result,float heading,float pitch) {
    using Op=Arithmetic<Real>;
    float hs,hc,ps,pc;
    const int h=math::IntegerConversion::ToInt32(Op::Multiply(Load(heading),65536));
    math::SineAndCosineFromWord(&hs,&hc,static_cast<unsigned short>(h/360));
    const int p=math::IntegerConversion::ToInt32(Op::Multiply(Load(pitch),65536));
    math::SineAndCosineFromWord(&ps,&pc,static_cast<unsigned short>(p/360));
    result[0]=math::StoreCalculation32(Op::MultiplyMemory(Load(ps),hc));
    result[1]=math::StoreCalculation32(Op::MultiplyMemory(Load(ps),hs));
    result[2]=math::StoreCalculation32(Load(pc));
}
template<class Real> void Cartesian(float* out,const float* source) {
    using Op=Arithmetic<Real>;
    const Value x=Load(source[0]),y=Load(source[1]),z=Load(source[2]);
    const Value squared=Op::Add(Op::Add(Op::Multiply(x,x),Op::Multiply(y,y)),Op::Multiply(z,z));
    const float length=math::StoreCalculation32(math::RoundCalculation<Real>(::nfs::SquareRoot(squared)));
    const int heading=math::TableAngle(source[0],source[1])&65535;
    const float ratio=math::StoreCalculation32(Op::Divide(Load(source[2]),Load(length)));
    const int pitch=(0x4000-math::ArcSine_45dd10(ratio))&65535;
    out[2]=length;out[0]=heading;out[1]=pitch;
}
}
int DirectionalLights::Build(LightContext* context,LightRig& rig,const float* position,const void* extra,const void* basis,DirectionalLightRuntime& runtime) {
    return Build(context,rig,position,extra,basis,runtime,nullptr);
}
int DirectionalLights::Build(LightContext* context,LightRig& rig,const float* position,const void* extra,const void* basis,DirectionalLightRuntime& runtime,const float* skyDirection) {
    if(context==nullptr) return -1;
    return math::WithPrecision([&]<class Real>() {
        using Op=Arithmetic<Real>;
        alignas(16) float inverse[16];math::eInvertRotationMatrix(inverse,basis);
        alignas(16) float direction[3][4],colour[3][3];
        for(unsigned i=0;i<3;++i) {
            auto& record=rig.lights[i];auto* out=direction[i];
            switch(record.kind) {
            case 0:case 1: {
                const float pitch=math::StoreCalculation32(Op::SubtractMemory(90,record.pitch));
                const float heading=math::StoreCalculation32(Op::Add(Load(record.heading),180));
                Spherical<Real>(out,heading,pitch);
                if(record.kind==1) {
                    float turned[4];turned[0]=math::StoreCalculation32(-Load(out[1]));turned[1]=math::StoreCalculation32(-Load(out[2]));turned[2]=math::StoreCalculation32(Load(out[0]));turned[3]=0;
                    math::eMulVector(turned,inverse,turned);for(unsigned n=0;n<3;++n) Put(out+n,Bits(turned[n]));
                }
                break;
            }
            case 2:case 3: {
                const volatile float* direction=skyDirection ? skyDirection : runtime.sky(runtime.context)+96;float source[3];
                for(unsigned n=0;n<3;++n) {
                    if(record.kind==2) Put(source+n,Bits(direction[n]));
                    else source[n]=math::StoreCalculation32(-Load(direction[n]));
                }
                float angles[3];Cartesian<Real>(angles,source);
                const auto headingWord=static_cast<unsigned short>(math::IntegerConversion::ToInt32FromFloat(angles[0]));
                const auto pitchWord=static_cast<unsigned short>(math::IntegerConversion::ToInt32FromFloat(angles[1]));
                const float unit=std::bit_cast<float>(0x3bb40000u);
                const Value heading=Op::Multiply(headingWord,Load(unit));
                const Value pitch=Op::Add(Op::Multiply(pitchWord,Load(unit)),90);
                const float turnedHeading=math::StoreCalculation32(Op::AddMemory(heading,record.heading));
                const float turnedPitch=math::StoreCalculation32(Op::AddMemory(pitch,record.pitch));
                Spherical<Real>(out,math::StoreCalculation32(Op::Add(Load(turnedHeading),180)),math::StoreCalculation32(Op::Subtract(90,Load(turnedPitch))));
                break;
            }
            case 4:
                for(unsigned n=0;n<3;++n) out[n]=math::StoreCalculation32(Op::SubtractMemory(Load(rig.position[n]),position[n]));
                break;
            default:break;
            }
            const Value intensity=Load(record.intensity);
            for(unsigned n=0;n<3;++n) colour[i][n]=math::StoreCalculation32(Op::Multiply(Op::MultiplyMemory(intensity,record.colour[n]),255));
        }
        if(extra!=nullptr) {
            alignas(16) float carry[16];math::eInvertRotationMatrix(carry,extra);
            for(auto& vector:direction) math::eMulVector3(vector,carry,vector);
        }
        alignas(16) float normal[3][3];
        for(unsigned i=0;i<3;++i) {
            math::NormaliseThree(normal[i],direction[i]);
            for(unsigned n=0;n<3;++n) colour[i][n]=math::StoreCalculation32(Op::Multiply(Load(colour[i][n]),Load(std::bit_cast<float>(0x3b808081u))));
        }
        for(unsigned i=0;i<3;++i) for(unsigned n=0;n<3;++n) context->directionWords[n][i]=Bits(normal[i][n]);
        for(unsigned i=0;i<3;++i) for(unsigned n=0;n<3;++n) context->colourWords[i][n]=Bits(colour[i][n]);
        return 1;
    });
}
void DirectionalLights::Apply(LightContext* context,const void* view,DirectionalLightRuntime& runtime) {
    if(context==nullptr||context->disabled!=0) return;
    auto* shader=&runtime.shader(runtime.context);
    if(shader->kind!=4||shader->vectorColourEnabled!=0) {
        void* handle=shader->parameters->lightColours;
        if(handle!=nullptr) {
            runtime.matrix(runtime.context,shader->material,handle,const_cast<const unsigned*>(context->colourWords[0]));
            shader=&runtime.shader(runtime.context);
        }
        handle=shader->parameters->lightDirections;
        if(handle!=nullptr) runtime.matrix(runtime.context,shader->material,handle,const_cast<const unsigned*>(context->directionWords[0]));
        return;
    }
    math::WithPrecision([&]<class Real>() {
        using Op=Arithmetic<Real>;
        alignas(16) float colours[3][3],columns[2][4];
        for(unsigned i=0;i<3;++i) for(unsigned n=0;n<3;++n) Put(&colours[i][n],context->colourWords[i][n]);
        for(unsigned i=0;i<2;++i) {for(unsigned n=0;n<3;++n) Put(&columns[i][n],context->directionWords[n][i]);columns[i][3]=0;}
        for(unsigned i=0;i<2;++i) {
            platform::render::SceneLight light;light.kind=platform::render::LightKind::Directional;
            for(unsigned n=0;n<3;++n) light.diffuse[n]=math::StoreCalculation32(Op::MultiplyMemory(Load(runtime.diffuseScale),colours[i][n]));
            for(unsigned n=0;n<3;++n) light.specular[n]=math::StoreCalculation32(Op::MultiplyMemory(Load(runtime.specularScale),colours[i][n]));
            alignas(16) float turned[4];math::eMulVector(turned,view,columns[i]);
            for(unsigned n=0;n<3;++n) light.direction[n]=math::StoreCalculation32(-Load(turned[n]));
            runtime.light(runtime.context,i,light);
            const auto tiny=[&](float value) {return std::fabs(Load(value))<Load(runtime.epsilon);};
            if(!tiny(light.direction[0])||!tiny(light.direction[1])||!tiny(light.direction[2])) runtime.enable(runtime.context,i,true);
        }
        runtime.enable(runtime.context,2,true);
    });
}
} // namespace nfs::render
