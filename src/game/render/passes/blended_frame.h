#pragma once
#include "game/render/lighting/blended_shader_parameters.h"
namespace nfs::render {
struct BlendedVertex { float x, y, z, w, u, v; };
void BuildBlendedQuad(unsigned width, unsigned height, BlendedVertex (&quad)[4]);
struct BlendedFramePass {
    virtual void* Surface(int index) = 0;
    virtual void* Display() = 0;
    virtual void Begin(void* target, unsigned& width, unsigned& height) = 0;
    virtual void BindSource(int index) = 0;
    virtual void BindReduced() = 0;
    virtual void DisableDepthTest() = 0;
    virtual void ForgetVertexBuffer() = 0;
    virtual void Draw(unsigned pass, const BlendedVertex (&quad)[4]) = 0;
    virtual void SetTarget(void* target) = 0;
    virtual void Finish() = 0;
};
void RenderBlendedFrame(volatile int& current, const volatile unsigned char& direct,
                        BlendedFramePass&, BlendedShaderEnvironment&, BlendedShaderParameters&);
}

namespace nfs::render {
struct BlendedFrameShader {
    void* context;
    platform::render::Material* volatile material;
    void* volatile sourceHandle;
    void* volatile reducedHandle;
    void* volatile vertexDeclaration;
    void (*begin)(void*);
    void (*end)(void*);
};
struct BlendedFrameView {
    void* volatile colourSurface;
    void* volatile depthSurface;
    volatile unsigned width, height;
};
// Owners remain borrowed and live. The shader selected at entry stays fixed;
// its material and handles, the device, and textures are re-read at each use.
struct BlendedFrameRuntime {
    void* context;
    void* volatile& device;
    void* const volatile* surfaces;
    void* const volatile* textures;
    void* const volatile& display;
    void* const volatile& reduced;
    BlendedFrameShader* volatile& activeShader;
    BlendedFrameView* volatile& activeView;
    void* volatile& vertexBuffer;
    void (*flush)(void*);
};
class PlatformBlendedFramePass final : public BlendedFramePass {
public:
    PlatformBlendedFramePass(BlendedFrameRuntime& runtime, BlendedFrameShader& shader)
        : runtime_(runtime), shader_(shader) {}
    void* Surface(int index) override;
    void* Display() override;
    void Begin(void* target, unsigned& width, unsigned& height) override;
    void BindSource(int index) override;
    void BindReduced() override;
    void DisableDepthTest() override;
    void ForgetVertexBuffer() override;
    void Draw(unsigned pass, const BlendedVertex (&quad)[4]) override;
    void SetTarget(void* target) override;
    void Finish() override;
private:
    BlendedFrameRuntime& runtime_;
    BlendedFrameShader& shader_;
};
} // namespace nfs::render
