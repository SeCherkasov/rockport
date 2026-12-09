#pragma once

namespace nfs::platform::render { struct Material; struct MaterialTechnique; }
namespace nfs::render { struct ShaderBase; }
namespace nfs::render::xbox360 {
// Independent source resources: 2DNOISE, generated Noise3DVolume and the
// diffuse-key-specific opacity record. Never substitute diffuse for opacity.
struct GrassTextures { void* noise2D; void* volume; };
bool ResolveGrassTextures(void* nativeDevice,GrassTextures&);
bool PublishGrassTextures(platform::render::Material*,const GrassTextures&);
unsigned GrassOpacityKey(unsigned diffuseKey);
bool GrassOpacityReady(unsigned baselineDiffuseKey);
// Resolve before beginning a draw's material; absence selects authored Grass.
platform::render::MaterialTechnique* GrassDrawTechnique(ShaderBase&,const void* baselineDiffuseRecord);
unsigned GrassDrawPassCount(const ShaderBase&,unsigned authoredPasses);
unsigned PublishGrassDrawTextures(ShaderBase&,const void* baselineDiffuseRecord);
} // namespace nfs::render::xbox360
