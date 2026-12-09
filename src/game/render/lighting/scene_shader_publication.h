#pragma once
#include "game/render/lighting/lighting_publication.h"
namespace nfs::render {
struct LightShaderState;
struct SceneEnvironmentColourSource {
    const volatile float* colour;
    const volatile float* fade;
    const volatile float* alpha;
    bool xboxProfile;
};
// Colour-producing component of the complete 6D71F0 publication below.
void PublishEnvironmentColour(LightShaderState&,const SceneEnvironmentColourSource&,LightingPublication&);

struct __attribute__((may_alias)) SceneShaderFrame {
#if defined(__i386__)
    unsigned reserved;
#endif
    volatile unsigned index;
};
#if defined(__i386__)
static_assert(__builtin_offsetof(SceneShaderFrame,index)==4);
#endif
struct SceneShaderEnvironmentRecord {
    const volatile float* fade;
    const volatile float* alpha;
};
// Borrowed live owners. Every service is required; publications may replace the
// current frame, material, handles, textures and dimensions for subsequent reads.
struct SceneShaderEnvironment {
    void* context;
    LightingPublication lighting;
    const volatile float& ambientScale;
    const volatile unsigned& scalarWord;
    const volatile int& shadowPassCount;
    const volatile unsigned& depthEnabled;
    SceneShaderFrame* (*frame)(void*);
    SceneShaderEnvironmentRecord (*record)(void*,unsigned index);
    const float* (*viewProjection)(void*,unsigned index);
    bool (*xboxProfile)(void*);
    LightShaderState& (*shader)(void*);
    void* (*reflectionTexture)(void*);
    void* (*shadowDepthTexture)(void*);
    void* (*shadowColourTexture)(void*);
    unsigned (*shadowWidth)(void*);
    void (*texture)(void*,platform::render::Material*,void* handle,void* resource);
    void (*floatWord)(void*,platform::render::Material*,void* handle,unsigned);
    void (*multiply)(void*,float*,const float*,const float*);
};
void PublishSceneEnvironmentAndShadow(LightShaderState&,SceneShaderEnvironment&);
struct __attribute__((may_alias)) SceneShaderTexture {
#if defined(__i386__)
    unsigned char reserved[0x18];
#endif
    void* volatile resource;
};
struct SceneShaderTextureLookup { bool found; SceneShaderTexture* texture; };
struct SceneShaderTextureEnvironment {
    SceneShaderEnvironment& environment;
    const volatile unsigned char& cubeEnabled;
    const volatile unsigned& textureKey;
    SceneShaderTexture* volatile& sharedTexture;
    bool (*inGame)(void*);
    void* (*cubeTexture)(void*,bool inGame);
    SceneShaderTextureLookup (*findTexture)(void*,unsigned key);
    unsigned (*shadowHeight)(void*);
    const float* (*shadowViewProjection)(void*);
    void (*matrix)(void*,platform::render::Material*,void* handle,const float*);
};
void PublishSceneShadowProjection(LightShaderState&,SceneShaderTextureEnvironment&);
void PublishSceneShadowTextures(LightShaderState&,SceneShaderTextureEnvironment&);
void PublishSceneSharedTexturesAndLighting(LightShaderState&,SceneShaderTextureEnvironment&);
} // namespace nfs::render
