#include "game/render/shaders/xbox360_exclusive.h"
#include "game/render/shaders/xbox360_grass_parameters.h"
#include "game/render/shaders/xbox360_grass_textures.h"
#include "game/render/shaders/xbox360_water_parameters.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/shader_resources.h"
#include "game/render/shaders/shader_techniques.h"
#include "platform/render/native.h"

#include <algorithm>

namespace nfs::render::xbox360 {
namespace {
struct SourceOwner { const char* name; unsigned declaration,hookTemplate; };
// ASI setup100391ee..10039413 (record stride0x90) and factory-byte patches
// 006d6474..006d6478. DebugPoly additionally copies the complete format9 record.
// Factory selector3 is not registry index3: 6D6092 dispatches it through
// 6D6424[3] to 6D61CD, which installs Shader06 (8AF24C), registry slot4.
constexpr SourceOwner sources[]{
    {"WaterSeaShader",24,0}, {"GrassNormalMap",25,0},
    {"CarNormalMap",26,4}, {"DebugPoly",9,0}, {"Grass",28,0},
};
}
ExclusiveShaderBank::~ExclusiveShaderBank() { Reset(); }
void ExclusiveShaderBank::Reset() {
    ready_=false;
    ++generation_;
    if(generation_==0) ++generation_;
    for(auto& shader:shaders_) {
        if(shader.material) platform::render::ReleaseMaterial(shader.material);
        if(shader.vertexDeclaration) platform::render::native::ReleaseObject(shader.vertexDeclaration);
        shader={};
    }
}
bool ExclusiveShaderBank::Prepare(void* device,platform::render::SharedMaterialParameters* shared) {
    if(ready_) return true;
    if(!device || !shared) return false;
    for(unsigned i=0;i<shaders_.size();++i) {
        const auto& source=sources[i];
        const auto* hook=ShaderRegistry::Read(source.hookTemplate);
        if(!hook || !hook->params) { Reset(); return false; }
        auto& shader=shaders_[i];
        // Use the original shader-class hooks, while keeping every mutable
        // material/parameter/technique/declaration cell owned by this bank.
        shader.vptr=hook->vptr;
        shader.formatIndex=24+i;
        std::copy_n(hook->params,kShaderParamCount,parameters_[i].begin());
        for(auto& parameter:parameters_[i]) parameter.handle=nullptr;
        shader.params=parameters_[i].data();
        shader.vertexStride=ShaderTechniques::CreateProfileDeclaration(shader,source.declaration);
        if(!shader.vertexDeclaration || shader.vertexStride==0 ||
           platform::render::native::CreateProfileMaterial(device,GraphicsProfile::Xbox360,
                source.name,shared,&shader.material)!=0) { Reset(); return false; }
        ShaderResources::BindParameters(shader);
        // New FX owners need the same engine filter/blend initialization as registry owners.
        ShaderResources::ApplyDefaults(shader);
        if(shader.formatIndex==25 || shader.formatIndex==28) {
            GrassMaterialParameters values{};
            if(!ReadProvidedGrassMaterialParameters(values) ||
               PublishGrassMaterialParameters(shader.material,values)!=0) {
                Reset(); return false;
            }
        }
        // Choose this owner's own first supplied technique; PC's numeric
        // technique index never crosses into an exclusive material instance.
        shader.technique=platform::render::TechniqueAt(shader.material,0);
        if(!shader.technique || platform::render::SelectTechnique(shader.material,shader.technique)!=0) {
            Reset(); return false;
        }
        shader.techniqueIndex=0;
        shader.passCount=platform::render::TechniquePassCount(shader.technique);
        const int quality=platform::render::TechniqueQuality(shader.technique);
        std::fill_n(shader.techniqueIndices,4,~0u);
        std::fill_n(shader.shaderLevels,4,-1);
        if(quality>=0 && quality<4) { shader.techniqueIndices[quality]=0; shader.shaderLevels[quality]=quality; }
        shader.maximumDetailLevel=quality;
        shader.selectedDetailLevel=quality;
        shader.usesShaderProgram=1;
        if(shader.passCount==0) { Reset(); return false; }
    }
    ready_=true;
    return true;
}
GeometryShaderBinding ExclusiveShaderBank::Resolve(const GeometrySource& source,unsigned incomingType) {
    if(source.profile!=GraphicsProfile::Xbox360 || source.generation==0 || !ready_ ||
       incomingType<24 || incomingType>28) return {};
    return {&shaders_[incomingType-24],source.generation,generation_};
}
bool ExclusiveShaderBank::PrepareGrassTextures(void* device) {
    GrassTextures textures{};
    if(!ready_ || !ResolveGrassTextures(device,textures)) return false;
    const bool normal=PublishGrassTextures(shaders_[1].material,textures);
    const bool plain=PublishGrassTextures(shaders_[4].material,textures);
    return normal && plain;
}
bool ExclusiveShaderBank::PrepareWaterTextures() {
    WaterTextures inputs{};
    return ready_ && ResolveWaterTextures(inputs) && PublishWaterTextures(shaders_[0].material,inputs);
}
bool ExclusiveShaderBank::IsCurrent(const GeometryShaderBinding& binding) const {
    if(!ready_ || binding.sourceGeneration==0 || binding.ownerGeneration!=generation_) return false;
    for(const auto& shader:shaders_) if(binding.shader==&shader) return true;
    return false;
}
} // namespace nfs::render::xbox360
