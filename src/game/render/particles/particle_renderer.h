#pragma once

namespace nfs::render {
struct EmitterSystem;
struct ParticlePrefix;

class ParticleRenderer {
public:
    static void Render(EmitterSystem& system, void* context);
    static bool BeginPass(void* context, void* texture, int particleCount);
    static void EndPass();
    static void TransformQuad(ParticlePrefix* particle, const float* first,
                              const float* second, const float* axis,
                              float* secondSink, float* firstSink);
};
}
