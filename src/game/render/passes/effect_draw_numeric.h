#pragma once
namespace nfs::render {
int EffectBoundsDepth(const float* box, const void* frame, const void* viewProjection,
                      const float& cameraDepth);
unsigned CompositorBlendColour(bool useView, float amount, float scale, bool grading);
float EffectFogLevel(float base, float effect);
}
