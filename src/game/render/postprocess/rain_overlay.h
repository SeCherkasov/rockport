#pragma once
#include "game/render/passes/native_postprocess_pass.h"
#include "game/render/postprocess/screen_effect_geometry.h"
#include "platform/render/materials.h"

namespace nfs::render {
struct RainOverlayShader {
    void* owner;
    void (*begin)(void*);
    void (*end)(void*);
    platform::render::Material* volatile material;
    void* volatile declaration;
    platform::render::MaterialParameter *source, *droplet, *fade, *center;
};
struct RainOverlayFrame {
    PostprocessPassState& copy;
    PostprocessPassSink& sink;
    volatile int& surfaceIndex;
    void* const volatile* surfaces;
    void* const volatile* textures;
    void* const volatile& displaySurface;
    void* const volatile& device;
    RainOverlayShader* volatile& active;
    RainOverlayShader& shader;
    const world::RainDropList* const volatile& drops;
    const volatile float& aspect;
    void* owner;
    void* (*dropletTexture)(void*);
};
void DrawRainOverlay(RainOverlayFrame&, bool direct);
}
