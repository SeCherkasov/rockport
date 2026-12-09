#include "game/render/shaders/xbox360_water_parameters.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/textures/road_reflection_targets.h"
#include "game/string/string.h"
#include "platform/render/materials.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstring>

namespace nfs::render { void* GetTextureInfo_503400(unsigned,int,int); }
namespace nfs::render::xbox360 {
namespace {
void* WaveTexture() {
    // gWaterSeaShader(1005d110), WAVENORMALMAPTEX handle+b8:
    // ASI10034cbf..10034ceb uses the exact SFX_WAVES_NORM resource.
    const unsigned key=str::Hash("SFX_WAVES_NORM");
    void* baseline=GetTextureInfo_503400(key,0,0);
    unsigned actualKey=0;
    if(baseline) std::memcpy(&actualKey,static_cast<const unsigned char*>(baseline)+0x24,4);
    if(actualKey!=key) baseline=nullptr;
    const void* record=ResolvePreparedProfileTexture(key,baseline);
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
}
bool ResolveWaterTextures(WaterTextures& inputs) {
    // ASI10034d19..10034d28 /10036404..10036413: REFLECTEDTEX is
    // the road-reflection primary texture at original00982a6c. Distortion
    // comes from the wave normal in the shader, not a substituted scene target.
    inputs={WaveTexture(),RoadReflectionTargets::Slots().primaryTexture};
    return inputs.waveNormal && inputs.reflection;
}
bool PublishWaterTextures(platform::render::Material* material,const WaterTextures& inputs) {
    if(!material || !inputs.waveNormal || !inputs.reflection) return false;
    // ASI10034aed snapshots animation time at008f8308;10034d2e..10034d9f
    // and10036419..10036485 publish this vector to TEXTUREOFFSET.
    const float seconds=*reinterpret_cast<const volatile float*>(NFS_AT(data_008F8308));
    volatile float x=seconds*0.05f;
    volatile float y=seconds*-0.025f;
    const float offset[4]={x,y,0.0f,0.0f};
    auto* const parameter=platform::render::FindMaterialParameter(material,"vTextureOffset");
    const bool movement=parameter && platform::render::MaterialSetVector(material,parameter,offset)>=0;
    const bool wave=Bind(material,"WaterWaveTexture",inputs.waveNormal);
    const bool reflection=Bind(material,"WaterReflectionTexture",inputs.reflection);
    return movement && wave && reflection;
}
unsigned PublishWaterDrawTextures(ShaderBase& shader) {
    if(shader.formatIndex!=24 || !shader.material ||
       !platform::render::FindMaterialParameter(shader.material,"WaterWaveTexture")) return 0;
    WaterTextures inputs{};
    return ResolveWaterTextures(inputs) && PublishWaterTextures(shader.material,inputs)?0u:1u;
}
} // namespace nfs::render::xbox360
