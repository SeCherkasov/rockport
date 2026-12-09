#include "game/render/lighting/scene_light.h"
#include "game/render/lighting/scene_shader_publication.h"
#include "game/render/lighting/lighting_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::math {void NormaliseThree(float*,const float*);}
namespace nfs::render {
namespace {
using namespace lighting_detail;
void CopyBits(float& destination,unsigned bits) {*reinterpret_cast<Word*>(&destination)=bits;}
}
void PublishAmbientLight(LightShaderState& owner,const volatile float& scale,LightingPublication& output) {
    const volatile float* sky=output.sky(output.context);
    math::WithPrecision([&]<class Real>() {
        using Op=Arithmetic<Real>;
        alignas(16) float colour[4];
        for(unsigned i=0;i<3;++i) {
            const Value value=Op::MultiplyMemory(Load(scale),sky[8+i]);
            colour[i]=value<1?math::StoreCalculation32(value):1;
        }
        CopyBits(colour[3],Bits(sky[11]));
        void* const handle=owner.parameters->ambientColour;
        if(handle!=nullptr) {
            output.vector(output.context,owner.material,handle,colour);
            sky=output.sky(output.context);
        }
        if(owner.vectorColourEnabled!=0||owner.parameters->directionVector==nullptr) return;
        alignas(16) float direction[3];
        for(unsigned i=0;i<3;++i) CopyBits(direction[i],Bits(sky[96+i]));
        math::NormaliseThree(direction,direction);
        auto* const material=owner.material;
        alignas(16) float vector[4];
        for(unsigned i=0;i<3;++i) vector[i]=math::StoreCalculation32(Op::Multiply(Load(direction[i]),-1));
        vector[3]=0;
        output.vector(output.context,material,owner.parameters->directionVector,vector);
    });
}
void SceneLight::Apply(LightShaderState& owner,LightingPublication& output) {
    const volatile float* const light=output.sky(output.context);
    math::WithPrecision([&]<class Real>() {
        using Op=Arithmetic<Real>;
        alignas(16) float colour[4];
        for(unsigned i=0;i<3;++i) {
            const Value value=Load(light[12+i]);
            colour[i]=value<1?math::StoreCalculation32(value):1;
        }
        CopyBits(colour[3],Bits(light[15]));
        const volatile float* const intensity=light+15;
        auto* const shader=owner.parameters;
        void* const colourHandle=shader->colourVector;
        if(colourHandle!=nullptr&&owner.vectorColourEnabled!=0) {
            auto* const material=owner.material;
            output.vector(output.context,material,colourHandle,colour);return;
        }
        if(shader->packedColour==nullptr) return;
        alignas(16) float direction[3];
        for(unsigned i=0;i<3;++i) CopyBits(direction[i],Bits(light[0x180/4+i]));
        math::NormaliseThree(direction,direction);
        auto* const material=owner.material;
        alignas(16) float vector[4];
        for(unsigned i=0;i<3;++i) vector[i]=math::StoreCalculation32(Op::Multiply(Load(direction[i]),-1));
        vector[3]=0;
        void* const directionHandle=owner.parameters->directionVector;
        output.vector(output.context,material,directionHandle,vector);
        auto pack=[&](float channel) {
            const Value scaled=Op::Multiply(Op::MultiplyMemory(Load(channel),*intensity),255);
            const unsigned value=unsigned(math::IntegerConversion::ToInt64(scaled));
            return value>=255?255u:value;
        };
        const unsigned red=pack(colour[0]),green=pack(colour[1]),blue=pack(colour[2]);
        const unsigned packed=(((red|0xffffff00u)<<8|(green&255u))<<8)|(blue&255u);
        auto* const target=owner.material;
        output.integer(output.context,target,owner.parameters->packedColour,packed);
    });
}
void PublishEnvironmentColour(LightShaderState& owner,const SceneEnvironmentColourSource& source,LightingPublication& output) {
    math::WithPrecision([&]<class Real>() {
        using Op=Arithmetic<Real>;
        const Value fade=source.fade!=nullptr?Load(*source.fade):0;
        const Value weight=Op::Subtract(1,fade);
        alignas(16) float block[4];
        if(source.xboxProfile) {
            for(unsigned i=0;i<4;++i) CopyBits(block[i],Bits(source.colour[i]));
        } else {
            for(unsigned i=0;i<3;++i) block[i]=math::StoreCalculation32(Op::MultiplyMemory(weight,source.colour[i]));
            block[3]=source.alpha!=nullptr?math::StoreCalculation32(Load(*source.alpha)):0;
        }
        void* const handle=owner.parameters->sceneColour;
        if(handle!=nullptr) output.vector(output.context,owner.material,handle,block);
    });
}
namespace {
void PublishScalar(LightShaderState& owner,SceneShaderEnvironment& environment) {
    if(void* const handle=owner.parameters->sharedScalar) {
        const unsigned value=environment.scalarWord;
        auto* const material=owner.material;
        environment.floatWord(environment.context,material,handle,value);
    }
}
void PublishShadowShare(LightShaderState& owner,SceneShaderEnvironment& environment) {
    // FILD32 is exact under PC24; rounding begins with the division.
    const int width=std::bit_cast<int>(environment.shadowWidth(environment.context));
    auto* const material=owner.material;
    const float share=math::WithPrecision([&]<class Real> {
        return math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(1)/math::Calculation(width)));
    });
    void* const handle=owner.parameters->shadowShare;
    environment.floatWord(environment.context,material,handle,std::bit_cast<unsigned>(share));
}
void PublishShadowChoice(LightShaderState& owner,SceneShaderEnvironment& environment) {
    const unsigned enabled=environment.depthEnabled;
    void* const depth=environment.shadowDepthTexture(environment.context);
    auto* const material=owner.material;
    void* const texture=enabled!=0?depth:environment.shadowColourTexture(environment.context);
    void* const handle=owner.parameters->shadowTexture;
    environment.texture(environment.context,material,handle,texture);
    PublishShadowShare(owner,environment);
}
bool ShadowKind(int kind) {
    switch(kind) {case 0:case 1:case 3:case 4:case 5:case 18:return true;default:return false;}
}
float HalfTexel(unsigned raw) {
    const int dimension=std::bit_cast<int>(raw);
    return math::WithPrecision([&]<class Real> {
        const auto fraction=math::RoundCalculation<Real>(math::Calculation(0.5)/math::Calculation(dimension));
        return math::StoreCalculation32(math::RoundCalculation<Real>(fraction+math::Calculation(0.5)));
    });
}
}
void PublishSceneEnvironmentAndShadow(LightShaderState& owner,SceneShaderEnvironment& environment) {
    void* const context=environment.context;
    if(SceneShaderFrame* const frame=environment.frame(context)) {
        const unsigned index=frame->index;
        const volatile float* const sky=environment.lighting.sky(environment.lighting.context);
        const auto record=environment.record(context,index);
        const SceneEnvironmentColourSource source{sky+16,record.fade,record.alpha,environment.xboxProfile(context)};
        PublishEnvironmentColour(owner,source,environment.lighting);
    }
    {
        auto& shader=environment.shader(context);
        auto* const material=shader.material;
        void* const texture=environment.reflectionTexture(context);
        void* const handle=shader.parameters->reflectionTexture;
        environment.texture(context,material,handle,texture);
    }
    PublishAmbientLight(owner,environment.ambientScale,environment.lighting);
    PublishScalar(owner,environment);
    SceneLight::Apply(owner,environment.lighting);
    if(owner.vectorColourEnabled==0) {
        SceneShaderFrame* const frame=environment.frame(context);
        alignas(16) float bias[16]{0.5f,0,0,0,0,-0.5f,0,0,0,0,1,0,0.5f,0.5f,0,1};
        if(const float* const source=environment.viewProjection(context,frame->index))
            environment.multiply(context,bias,source,bias);
        // 6D737E deliberately discards this product. The shared matrix provider
        // still performs the original numerical operation and its FP effects.
    }
    if(environment.shadowPassCount<=0||environment.frame(context)->index!=1) return;
    PublishShadowChoice(owner,environment);
}
void PublishSceneShadowProjection(LightShaderState& owner,SceneShaderTextureEnvironment& textures) {
    auto& environment=textures.environment;
    void* const context=environment.context;
    PublishAmbientLight(owner,environment.ambientScale,environment.lighting);
    auto* const parameters=owner.parameters;
    if(parameters->sceneColour!=nullptr) {
        const volatile float* const sky=environment.lighting.sky(environment.lighting.context);
        alignas(16) float colour[4];
        for(unsigned i=0;i<3;++i) CopyBits(colour[i],Bits(sky[16+i]));
        const auto record=environment.record(context,environment.frame(context)->index);
        CopyBits(colour[3],Bits(*record.alpha));
        void* const handle=parameters->sceneColour;
        auto* const material=owner.material;
        environment.lighting.vector(environment.lighting.context,material,handle,colour);
    }
    PublishScalar(owner,environment);
    SceneLight::Apply(owner,environment.lighting);
    if(environment.shadowPassCount<=0||!ShadowKind(owner.kind)||environment.frame(context)->index!=1) return;
    PublishShadowChoice(owner,environment);
    if(owner.kind!=18||owner.shadowProjectionCount<=0) return;
    const float x=HalfTexel(environment.shadowWidth(context));
    const unsigned height=textures.shadowHeight(context);
    const float* const view=textures.shadowViewProjection(context);
    const float y=HalfTexel(height);
    alignas(16) float bias[16]{0.5f,0,0,0,0,-0.5f,0,0,0,0,1,0,x,y,0,1};
    alignas(16) float product[16];
    environment.multiply(context,product,view,bias);
    auto& shader=environment.shader(context);
    auto* const material=shader.material;
    void* const handle=shader.parameters->shadowProjection;
    textures.matrix(context,material,handle,product);
}
void PublishSceneShadowTextures(LightShaderState& owner,SceneShaderTextureEnvironment& textures) {
    auto& environment=textures.environment;
    void* const context=environment.context;
    if(textures.cubeEnabled!=0) {
        const bool inGame=textures.inGame(context);
        auto& shader=environment.shader(context);
        auto* const material=shader.material;
        void* const handle=shader.parameters->environmentCube;
        void* const texture=textures.cubeTexture(context,inGame);
        environment.texture(context,material,handle,texture);
    }
    if(environment.shadowPassCount<=0||environment.frame(context)->index!=1) return;
    const unsigned enabled=environment.depthEnabled;
    auto* const material=owner.material;
    if(enabled!=0) {
        void* const depth=environment.shadowDepthTexture(context);
        void* const handle=owner.parameters->shadowTexture;
        environment.texture(context,material,handle,depth);
        void* const colour=environment.shadowColourTexture(context);
        auto* const again=owner.material;
        void* const colourHandle=owner.parameters->shadowColourTexture;
        environment.texture(context,again,colourHandle,colour);
    } else {
        void* const colour=environment.shadowColourTexture(context);
        void* const handle=owner.parameters->shadowTexture;
        environment.texture(context,material,handle,colour);
    }
    PublishShadowShare(owner,environment);
}
void PublishSceneSharedTexturesAndLighting(LightShaderState& owner,SceneShaderTextureEnvironment& textures) {
    auto& environment=textures.environment;
    void* const context=environment.context;
    const auto found=textures.findTexture(context,textures.textureKey);
    if(found.found) textures.sharedTexture=found.texture;
    auto& shader=environment.shader(context);
    auto* const material=shader.material;
    void* const handle=shader.parameters->sharedTexture;
    SceneShaderTexture* const held=textures.sharedTexture;
    void* const texture=held->resource;
    environment.texture(context,material,handle,texture);
    PublishAmbientLight(owner,environment.ambientScale,environment.lighting);
    SceneLight::Apply(owner,environment.lighting);
    if(environment.shadowPassCount<=0||!ShadowKind(owner.kind)||environment.frame(context)->index!=1) return;
    PublishShadowChoice(owner,environment);
}
} // namespace nfs::render
