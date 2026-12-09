#include "game/render/lighting/blended_shader_parameters.h"
#include "game/render/lighting/lighting_arithmetic.h"
#include <bit>
namespace nfs::render {
namespace {
unsigned Bits(const volatile float& value) { return lighting_detail::Bits(value); }
float Raw(const volatile float& value) { return std::bit_cast<float>(Bits(value)); }
struct AttributeLifetime {
    BlendedShaderServices& services;
    void* owner;
    bool active=true;
    ~AttributeLifetime() noexcept(false) { if(active) services.CloseAttribute(owner); }
};
template<class Real> void Publish(BlendedShaderEnvironment& env,BlendedShaderParameters& p) {
    using A=lighting_detail::Arithmetic<Real>;
    const auto load=lighting_detail::Load;
    const auto narrow=math::StoreCalculation32;
    auto& service=env.services;
    auto vector=[&](BlendedShaderParameter parameter,const float* value) {
        auto& target=service.Target();
        service.Vector(target.material,target.handles[unsigned(parameter)],value);
    };
    auto scalar=[&](BlendedShaderParameter parameter,unsigned value) {
        auto& target=service.Target();
        service.FloatWord(target.material,target.handles[unsigned(parameter)],value);
    };
    auto texture=[&](BlendedShaderParameter parameter,void* value) {
        auto& target=service.Target();
        service.Texture(target.material,target.handles[unsigned(parameter)],value);
    };
    auto interpolated=[&](unsigned low,unsigned high) {
        const auto span=A::SubtractMemory(load(Raw(env.tuning[high])),env.tuning[low]);
        return A::Subtract(load(Raw(env.tuning[high])),A::Multiply(load(Raw(env.blend)),span));
    };
    float value[4]{0,0,0,0};
    const bool second=service.SecondPass();
    float first;
    if(env.tuningEnabled) first=second?narrow(A::MultiplyMemory(load(Raw(env.tuning[13])),p.firstBlend)):Raw(p.firstBlend);
    else first=narrow(A::MultiplyMemory(second?interpolated(11,12):interpolated(9,10),p.firstBlend));
    // The complement uses the published first blend, which may be scaled.
    const float firstRest=narrow(A::Subtract(1,load(first)));
    value[0]=first;value[1]=firstRest;
    vector(BlendedShaderParameter::FirstBlend,value);
    const float scaled=narrow(A::MultiplyMemory(load(Raw(env.tuning[8])),p.scale));
    scalar(BlendedShaderParameter::Scale,std::bit_cast<unsigned>(second?narrow(A::Multiply(load(scaled),0.5)):scaled));
    const auto luminance=A::Add(A::Add(A::Multiply(load(Raw(p.colour[0])),load(0x1.b33334p-3f)),A::Multiply(load(Raw(p.colour[1])),load(0x1.6e48e8p-1f))),A::Multiply(load(Raw(p.colour[2])),load(0x1.275254p-4f)));
    auto top=A::AddMemory(A::MultiplyMemory(A::SubtractMemory(load(Raw(env.tuning[second?7:6])),env.tuning[5]),env.blend),env.tuning[5]);
    // This live tuning cell is written before counter selection.
    env.tuning[4]=1.0f;
    if(env.tuningEnabled) {
        const int raw=env.counter;
        auto count=math::Calculation(raw);
        if(raw<0) count=A::Add(count,4294967296.0);
        top=A::Multiply(count,load(0.0010000000474974513f));
        if(top>1) top=0;
    }
    const float topRest=narrow(A::Subtract(1,top));
    const auto weighted=A::Multiply(luminance,top);
    for(unsigned i=0;i<4;++i) value[i]=narrow(A::Add(A::MultiplyMemory(load(topRest),p.colour[i]),weighted));
    vector(BlendedShaderParameter::Colour,value);
    if(!env.tuningEnabled) p.level=narrow(second?interpolated(2,3):interpolated(0,1));
    value[0]=Raw(p.level);value[1]=narrow(A::SubtractMemory(1,p.level));value[2]=value[3]=0;
    vector(BlendedShaderParameter::Level,value);
    scalar(BlendedShaderParameter::Amount,Bits(p.amount));
    scalar(BlendedShaderParameter::Additive,std::bit_cast<unsigned>(narrow(A::Add(load(Raw(p.additive)),1))));
    scalar(BlendedShaderParameter::FinalAmount,Bits(p.finalAmount));
    const unsigned gate=service.PendingFlush();
    AttributeLifetime attribute{service,service.OpenAttribute()};
    unsigned trailing;
    if(gate) { scalar(BlendedShaderParameter::Attribute,0);trailing=0; }
    else { scalar(BlendedShaderParameter::Attribute,service.AttributeWord(attribute.owner));trailing=Bits(p.trailing); }
    scalar(BlendedShaderParameter::Trailing,trailing);
    env.publishedTrailing=Bits(p.trailing);
    texture(BlendedShaderParameter::SourceTexture,service.SourceTexture());
    texture(BlendedShaderParameter::StripTexture,env.stripTexture);
    value[0]=value[1]=value[2]=narrow(load(Raw(p.level)));value[3]=1;
    vector(BlendedShaderParameter::LevelColour,value);
    value[0]=value[1]=value[2]=narrow(A::SubtractMemory(1,p.level));
    vector(BlendedShaderParameter::LevelRest,value);
    value[0]=value[1]=value[2]=first;
    vector(BlendedShaderParameter::First,value);
    value[0]=value[1]=value[2]=firstRest;
    vector(BlendedShaderParameter::Complement,value);
    BakeColourStrip(reinterpret_cast<const float*>(&p),env.stripTexture,env.stripCount,env.stripTarget,true);
    env.stripReady=1;
    attribute.active=false;
    service.CloseAttribute(attribute.owner);
}
}
void PublishBlendedShaderParameters(BlendedShaderEnvironment& env,BlendedShaderParameters& parameters) {
    math::WithPrecision([&]<class Real>() { Publish<Real>(env,parameters); });
}
} // namespace nfs::render
