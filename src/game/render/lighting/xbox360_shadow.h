#pragma once

namespace nfs::render {
struct ShaderBase;
namespace xbox360_shadow {
// The target remains owned by ShadowTargets. Completion is invalidated before
// replacement/release; an unfinished pass can never become a sampled map.
void PrepareDepthTarget();
void BeginDepthPass();
void EndDepthPass(bool completed);
void InvalidateMap();
bool DepthPassActive();
unsigned PublishXbox360ShadowParameters(ShaderBase&, const void* diffuseTextureRecord);
unsigned Xbox360ShadowReadiness();
}  // namespace xbox360_shadow
}  // namespace nfs::render
