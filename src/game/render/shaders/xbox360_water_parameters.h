#pragma once

namespace nfs::platform::render { struct Material; }
namespace nfs::render { struct ShaderBase; }
namespace nfs::render::xbox360 {
struct WaterTextures { void* waveNormal; void* reflection; };
bool ResolveWaterTextures(WaterTextures&);
bool PublishWaterTextures(platform::render::Material*,const WaterTextures&);
unsigned PublishWaterDrawTextures(ShaderBase&);
} // namespace nfs::render::xbox360
