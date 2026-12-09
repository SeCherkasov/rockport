#include "game/render/shaders/xbox360_grass_textures.h"
#include "game/render/shaders/xbox360_grass_parameters.h"
#include "game/render/postprocess/xbox360_renderer.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/textures/profile_textures.h"
#include "game/string/string.h"
#include "platform/render/materials.h"
#include "platform/render/native.h"
#include <cstring>

namespace nfs::render { void* GetTextureInfo_503400(unsigned,int,int); }
namespace nfs::render::xbox360 {
namespace {
void* NativeTexture(const void* record) {
    if(!record) return nullptr;
    const void* platform;
    std::memcpy(&platform,record,sizeof(platform));
    if(!platform) return nullptr;
    void* texture;
    std::memcpy(&texture,static_cast<const unsigned char*>(platform)+0x18,sizeof(texture));
    return texture;
}
bool Bind(platform::render::Material* material,const char* name,void* texture) {
    auto* parameter=platform::render::FindMaterialParameter(material,name);
    return parameter && texture && platform::render::MaterialSetTexture(material,parameter,texture)>=0;
}
void* ExactRecord(unsigned key) {
    void* baseline=GetTextureInfo_503400(key,0,0);
    unsigned found=0;
    if(baseline) std::memcpy(&found,static_cast<const unsigned char*>(baseline)+0x24,sizeof(found));
    // GetTextureInfo can return the shared missing-texture record. It is not
    // evidence that this named source resource is present.
    if(found!=key) baseline=nullptr;
    return ResolvePreparedProfileTexture(key,baseline);
}
void* OpacityTexture(unsigned key) {
    const unsigned opacityKey=GrassOpacityKey(key);
    void* opacity=ExactRecord(opacityKey);
    // ASI1003196b..100319a5 retries the ordinary suffixed name if the
    // special shared opacity lookup returned the missing-texture record.
    if(!opacity && opacityKey!=str::HashSeeded("_OPACITY",key))
        opacity=ExactRecord(str::HashSeeded("_OPACITY",key));
    return NativeTexture(opacity);
}
}
bool ResolveGrassTextures(void* device,GrassTextures& textures) {
    // ASI100351ee..10035215 /1003528a..100352b1: named2DNOISE ->
    // Noise2D(+e0).10035243..10035252 /100352df..100352ee:
    // generated Noise3DVolume(10061144) -> VolumeMapTexture(+8c).
    const unsigned key=str::Hash("2DNOISE");
    void* record=ExactRecord(key);
    textures={NativeTexture(record),NoiseVolumeTexture(device)};
    return textures.noise2D && textures.volume;
}
bool PublishGrassTextures(platform::render::Material* material,const GrassTextures& textures) {
    if(!material || !textures.noise2D || !textures.volume) return false;
    const bool noise=Bind(material,"GrassNoiseTexture",textures.noise2D);
    const bool volume=Bind(material,"GrassVolumeTexture",textures.volume);
    return noise && volume;
}
unsigned GrassOpacityKey(unsigned diffuseKey) {
    // ASI10031921..10031955: four cliff/transition diffuse keys share
    // one opacity; others call1002dab0 (hash_seed + uppercase"_OPACITY").
    switch(diffuseKey) {
        case 0x319706cau: case 0x10bd9b5du:
        case 0x23ea3729u: case 0x0310cbbcu: return 0xda45656fu;
        default: return str::HashSeeded("_OPACITY",diffuseKey);
    }
}
bool GrassOpacityReady(unsigned diffuseKey) { return OpacityTexture(diffuseKey)!=nullptr; }
platform::render::MaterialTechnique* GrassDrawTechnique(ShaderBase& shader,const void* diffuse) {
    if((shader.formatIndex!=25 && shader.formatIndex!=28) || !shader.material) return nullptr;
    const auto* handles=platform::render::native::GrassMaterialParameterHandles(shader.material);
    if(!handles || !handles->height) return nullptr;
    unsigned key=0;
    if(diffuse) std::memcpy(&key,static_cast<const unsigned char*>(diffuse)+0x24,sizeof(key));
    // ASI100319bb..10031b21: no opacity retains the authored Grass route.
    // With opacity, format25 uses +40 (GrassTransition), format28 +44.
    const bool opacity=diffuse && OpacityTexture(key);
    const bool normalmap=opacity && shader.formatIndex==25;
    // Texture resolution stays live and precedes the current owner's lookup.
    handles=platform::render::native::GrassMaterialParameterHandles(shader.material);
    return handles ? (opacity ? (normalmap ? handles->transition : handles->transitionNoNormalmap)
                              : handles->grass) : nullptr;
}
unsigned GrassDrawPassCount(const ShaderBase& shader,unsigned authoredPasses) {
    if((shader.formatIndex!=25 && shader.formatIndex!=28) || !shader.technique) return authoredPasses;
    // ASI10031b25: ordinary Grass without opacity jumps back to10031a67,
    // joining the transition Begin and common MAXSHELLS cap10031a8c..10031acb.
    GrassMaterialParameters values{};
    // The committed bank requires this immutable resource. Never substitute
    // authored pass defaults if a caller reaches it before preparation.
    if(!ReadProvidedGrassMaterialParameters(values)) return 0;
    const float shells=values.maxShells;
    return shells>=static_cast<float>(authoredPasses) ? authoredPasses :
        shells>0.0f ? static_cast<unsigned>(shells) : 0u;
}
unsigned PublishGrassDrawTextures(ShaderBase& shader,const void* diffuse) {
    if((shader.formatIndex!=25 && shader.formatIndex!=28) || !shader.material) return 0;
    const auto* handles=platform::render::native::GrassMaterialParameterHandles(shader.material);
    if(!handles || !handles->height) return 0;
    unsigned key=0;
    if(diffuse) std::memcpy(&key,static_cast<const unsigned char*>(diffuse)+0x24,sizeof(key));
    // Source100319d3..100319ec binds opacity to handle+94, registered
    // as OpacityMap100379e2..100379fd. Absence cannot inherit prior mesh state.
    handles=platform::render::native::GrassMaterialParameterHandles(shader.material);
    auto* parameter=handles ? handles->opacityTexture : nullptr;
    // Missing opacity is ordinary Grass, not a missing required producer.
    // Clear the prior mesh's value explicitly; MaterialSetTexture accepts null.
    return parameter && platform::render::MaterialSetTexture(shader.material,parameter,
        diffuse ? OpacityTexture(key) : nullptr)>=0 ? 0u : 1u;
}
} // namespace nfs::render::xbox360
