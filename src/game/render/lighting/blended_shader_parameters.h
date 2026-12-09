#pragma once
#include "game/render/postprocess/colour_table_pixels.h"
namespace nfs::platform::render { struct Material; }
namespace nfs::render {
// The pointer-free numerical prefix also contains the three colour curves.
struct BlendedShaderParameters {
    float curvePrefix[36];
    volatile float firstBlend, scale, level;
    float unknown9c;
    volatile float colour[4];
    float curveTail[48];
    volatile float amount, additive, trailing, finalAmount;
    float reserved180[28];
};
static_assert(sizeof(BlendedShaderParameters)==0x1f0);
static_assert(__builtin_offsetof(BlendedShaderParameters,amount)==0x170);
enum class BlendedShaderParameter : unsigned {
    FirstBlend, Scale, Colour, Level, Amount, Additive, Trailing,
    FinalAmount, Attribute, First, Complement, LevelColour, LevelRest,
    SourceTexture, StripTexture, Count
};
struct BlendedShaderTarget {
    platform::render::Material* material;
    void* handles[unsigned(BlendedShaderParameter::Count)];
};
struct BlendedShaderServices {
    virtual bool SecondPass()=0;
    virtual BlendedShaderTarget& Target()=0;
    virtual void FloatWord(platform::render::Material*,void* handle,unsigned);
    virtual void Vector(platform::render::Material*,void* handle,const float*);
    virtual void Texture(platform::render::Material*,void* handle,void*);
    // Open includes collection lookup and the default-base fallback. Word
    // includes profile overrides, attribute lookup and the four-byte default.
    virtual void* OpenAttribute()=0;
    virtual unsigned AttributeWord(void* owner)=0;
    virtual void CloseAttribute(void* owner)=0;
    virtual unsigned PendingFlush()=0;
    virtual void* SourceTexture()=0;
};
struct BlendedShaderEnvironment {
    BlendedShaderServices& services;
    const volatile unsigned char& tuningEnabled;
    const volatile float& blend;
    const volatile int& counter;
    // Original 9018F4..901928, in their original contiguous order.
    volatile float* tuning;
    volatile unsigned& publishedTrailing;
    volatile unsigned& stripReady;
    void* const volatile& stripTexture;
    const volatile unsigned& stripCount;
    ColourTableTarget& stripTarget;
};
void PublishBlendedShaderParameters(BlendedShaderEnvironment&,BlendedShaderParameters&);
} // namespace nfs::render
