#pragma once

#include <array>
#include <bit>
#include <cstdint>
#include <tuple>
#include <type_traits>

namespace nfs::platform::render::gpu {

enum class Compare : unsigned { Never, Less, Equal, LessEqual, Greater, NotEqual, GreaterEqual, Always };
enum class FillMode : unsigned { Solid, Wireframe, Points };
enum class CullMode : unsigned { None, Clockwise, CounterClockwise };
enum class BlendFactor : unsigned { Zero, One, SourceColour, InverseSourceColour, SourceAlpha, InverseSourceAlpha, DestinationAlpha, InverseDestinationAlpha, DestinationColour, InverseDestinationColour, SourceAlphaSaturate, Constant, InverseConstant };
enum class BlendOperation : unsigned { Add, Subtract, ReverseSubtract, Minimum, Maximum };
enum class StencilOperation : unsigned { Keep, Zero, Replace, IncrementClamp, DecrementClamp, Invert, IncrementWrap, DecrementWrap };
enum class FogMode : unsigned { None, Exponential, ExponentialSquared, Linear };
enum class AddressMode : unsigned { Repeat, Mirror, Clamp, Border };
enum class Filter : unsigned { Nearest, Linear, Anisotropic };
enum class MipFilter : unsigned { None, Nearest, Linear };

struct RasterState {
    FillMode fill = FillMode::Solid;
    CullMode cull = CullMode::CounterClockwise;
    bool dither = false, multisample = true, pointSprites = false, scissor = false;
    float pointSize = 1, slopeBias = 0, depthBias = 0;
    unsigned sampleMask = ~0u;
    bool pointScale = false;
    unsigned clipPlanes = 0;
    bool depthClamp = false;
    bool operator==(const RasterState&) const = default;
};
struct DepthState {
    bool test = true, write = true;
    Compare compare = Compare::LessEqual;
    bool operator==(const DepthState&) const = default;
};
struct StencilFace {
    Compare compare = Compare::Always;
    StencilOperation fail = StencilOperation::Keep, depthFail = StencilOperation::Keep, pass = StencilOperation::Keep;
    bool operator==(const StencilFace&) const = default;
};
struct StencilState {
    bool enabled = false, twoSided = false;
    StencilFace front{}, back{};
    unsigned reference = 0, readMask = ~0u, writeMask = ~0u;
    bool operator==(const StencilState&) const = default;
};
struct BlendState {
    bool enabled = false, separateAlpha = false;
    BlendFactor source = BlendFactor::One, destination = BlendFactor::Zero;
    BlendOperation operation = BlendOperation::Add;
    BlendFactor alphaSource = BlendFactor::One, alphaDestination = BlendFactor::Zero;
    BlendOperation alphaOperation = BlendOperation::Add;
    unsigned constantColour = 0, colourMask = 15;
    bool srgbWrite = false;
    bool operator==(const BlendState&) const = default;
};
struct FragmentState {
    bool alphaTest = false;
    unsigned alphaReference = 0;
    Compare alphaCompare = Compare::Always;
    bool fogEnabled = false;
    FogMode fogMode = FogMode::None;
    unsigned fogColour = 0;
    float fogStart = 0, fogEnd = 0, fogDensity = 0;
    bool operator==(const FragmentState&) const = default;
};
struct PipelineState {
    RasterState raster{};
    DepthState depth{};
    StencilState stencil{};
    BlendState blend{};
    FragmentState fragment{};
    bool operator==(const PipelineState&) const = default;
};
struct SamplerDesc {
    AddressMode addressU = AddressMode::Repeat, addressV = AddressMode::Repeat, addressW = AddressMode::Repeat;
    unsigned borderColour = 0;
    Filter magFilter = Filter::Linear, minFilter = Filter::Linear;
    MipFilter mipFilter = MipFilter::None;
    float lodBias = 0;
    unsigned minimumLod = 0, anisotropy = 1;
    bool srgb = false;
    bool operator==(const SamplerDesc&) const = default;
};

inline bool ValidSampler(const SamplerDesc& s) {
    return static_cast<unsigned>(s.addressU)<=static_cast<unsigned>(AddressMode::Border) &&
        static_cast<unsigned>(s.addressV)<=static_cast<unsigned>(AddressMode::Border) &&
        static_cast<unsigned>(s.addressW)<=static_cast<unsigned>(AddressMode::Border) &&
        static_cast<unsigned>(s.magFilter)<=static_cast<unsigned>(Filter::Anisotropic) &&
        static_cast<unsigned>(s.minFilter)<=static_cast<unsigned>(Filter::Anisotropic) &&
        static_cast<unsigned>(s.mipFilter)<=static_cast<unsigned>(MipFilter::Linear);
}
inline bool ValidPipeline(const PipelineState& s) {
    const auto compare=[](Compare v){return static_cast<unsigned>(v)<=static_cast<unsigned>(Compare::Always);};
    const auto face=[&](const StencilFace& f){return compare(f.compare) && static_cast<unsigned>(f.fail)<=static_cast<unsigned>(StencilOperation::DecrementWrap) && static_cast<unsigned>(f.depthFail)<=static_cast<unsigned>(StencilOperation::DecrementWrap) && static_cast<unsigned>(f.pass)<=static_cast<unsigned>(StencilOperation::DecrementWrap);};
    const auto blend=[](BlendFactor v){return static_cast<unsigned>(v)<=static_cast<unsigned>(BlendFactor::InverseConstant);};
    return static_cast<unsigned>(s.raster.fill)<=static_cast<unsigned>(FillMode::Points) &&
        static_cast<unsigned>(s.raster.cull)<=static_cast<unsigned>(CullMode::CounterClockwise) && s.raster.pointSize>0 &&
        compare(s.depth.compare) && face(s.stencil.front) && face(s.stencil.back) &&
        blend(s.blend.source) && blend(s.blend.destination) && blend(s.blend.alphaSource) && blend(s.blend.alphaDestination) &&
        static_cast<unsigned>(s.blend.operation)<=static_cast<unsigned>(BlendOperation::Maximum) &&
        static_cast<unsigned>(s.blend.alphaOperation)<=static_cast<unsigned>(BlendOperation::Maximum) &&
        compare(s.fragment.alphaCompare) && static_cast<unsigned>(s.fragment.fogMode)<=static_cast<unsigned>(FogMode::Linear);
}

// These properties name individual fields in an authored material pass. They
// are unrelated to graphics API identifiers. A pass produces one state snapshot.
enum class PipelineProperty {
    Fill, Cull, Dither, Multisample, PointSprites, Scissor, PointSize, SlopeBias, DepthBias, SampleMask, PointScale, ClipPlanes,
    DepthTest, DepthWrite, DepthCompare,
    StencilEnabled, StencilTwoSided, StencilCompare, StencilFail, StencilDepthFail, StencilPass,
    StencilBackCompare, StencilBackFail, StencilBackDepthFail, StencilBackPass, StencilReference, StencilReadMask, StencilWriteMask,
    BlendEnabled, SeparateAlpha, BlendSource, BlendDestination, BlendOperation, AlphaBlendSource, AlphaBlendDestination, AlphaBlendOperation,
    BlendColour, ColourMask, SrgbWrite, AlphaTest, AlphaReference, AlphaCompare, FogEnabled, FogMode, FogColour, FogStart, FogEnd, FogDensity,
    DepthClamp
};
enum class SamplerProperty { AddressU, AddressV, AddressW, BorderColour, MagFilter, MinFilter, MipFilter, LodBias, MinimumLod, Anisotropy, Srgb };

template<class State, class Visitor>
inline bool VisitPipelineProperty(State& s, PipelineProperty property, Visitor&& visit) {
#define FIELD(key, field) case PipelineProperty::key: return visit(s.field)
#define FLOAT_FIELD(key, field) FIELD(key, field)
    switch(property) {
    FIELD(Fill,raster.fill);FIELD(Cull,raster.cull);FIELD(Dither,raster.dither);FIELD(Multisample,raster.multisample);
    FIELD(PointSprites,raster.pointSprites);FIELD(Scissor,raster.scissor);FLOAT_FIELD(PointSize,raster.pointSize);
    FLOAT_FIELD(SlopeBias,raster.slopeBias);FLOAT_FIELD(DepthBias,raster.depthBias);FIELD(SampleMask,raster.sampleMask);
    FIELD(PointScale,raster.pointScale);FIELD(ClipPlanes,raster.clipPlanes);FIELD(DepthTest,depth.test);FIELD(DepthWrite,depth.write);FIELD(DepthCompare,depth.compare);
    FIELD(StencilEnabled,stencil.enabled);FIELD(StencilTwoSided,stencil.twoSided);FIELD(StencilCompare,stencil.front.compare);
    FIELD(StencilFail,stencil.front.fail);FIELD(StencilDepthFail,stencil.front.depthFail);FIELD(StencilPass,stencil.front.pass);
    FIELD(StencilBackCompare,stencil.back.compare);FIELD(StencilBackFail,stencil.back.fail);FIELD(StencilBackDepthFail,stencil.back.depthFail);FIELD(StencilBackPass,stencil.back.pass);
    FIELD(StencilReference,stencil.reference);FIELD(StencilReadMask,stencil.readMask);FIELD(StencilWriteMask,stencil.writeMask);
    FIELD(BlendEnabled,blend.enabled);FIELD(SeparateAlpha,blend.separateAlpha);FIELD(BlendSource,blend.source);FIELD(BlendDestination,blend.destination);FIELD(BlendOperation,blend.operation);
    FIELD(AlphaBlendSource,blend.alphaSource);FIELD(AlphaBlendDestination,blend.alphaDestination);FIELD(AlphaBlendOperation,blend.alphaOperation);
    FIELD(BlendColour,blend.constantColour);FIELD(ColourMask,blend.colourMask);FIELD(SrgbWrite,blend.srgbWrite);
    FIELD(AlphaTest,fragment.alphaTest);FIELD(AlphaReference,fragment.alphaReference);FIELD(AlphaCompare,fragment.alphaCompare);
    FIELD(FogEnabled,fragment.fogEnabled);FIELD(FogMode,fragment.fogMode);FIELD(FogColour,fragment.fogColour);
    FLOAT_FIELD(FogStart,fragment.fogStart);FLOAT_FIELD(FogEnd,fragment.fogEnd);FLOAT_FIELD(FogDensity,fragment.fogDensity);
    FIELD(DepthClamp,raster.depthClamp);
    }
#undef FIELD
#undef FLOAT_FIELD
    return false;
}
inline void Assign(PipelineState& s, PipelineProperty property, unsigned value) {
    VisitPipelineProperty(s, property, [value](auto& field) {
        using Field = std::remove_cvref_t<decltype(field)>;
        if constexpr (std::is_same_v<Field, float>) field = std::bit_cast<float>(value);
        else field = static_cast<Field>(value);
        return true;
    });
}
inline void Assign(SamplerDesc& s, SamplerProperty property, unsigned value) {
#define FIELD(key, field) case SamplerProperty::key: s.field = static_cast<decltype(s.field)>(value); break
    switch(property) {
    FIELD(AddressU,addressU);FIELD(AddressV,addressV);FIELD(AddressW,addressW);FIELD(BorderColour,borderColour);
    FIELD(MagFilter,magFilter);FIELD(MinFilter,minFilter);FIELD(MipFilter,mipFilter);
    case SamplerProperty::LodBias:s.lodBias=std::bit_cast<float>(value);break;
    FIELD(MinimumLod,minimumLod);FIELD(Anisotropy,anisotropy);FIELD(Srgb,srgb);
    }
#undef FIELD
}

// Cache keys and recipe files encode fields explicitly; object padding never
// enters cache identity, and changing the contract invalidates the recipe version.
template<class State> auto PipelineFields(State& s) {
    return std::tie(s.raster.fill,s.raster.cull,s.raster.dither,s.raster.multisample,s.raster.pointSprites,s.raster.scissor,
        s.raster.pointSize,s.raster.slopeBias,s.raster.depthBias,s.raster.sampleMask,s.raster.pointScale,s.raster.clipPlanes,
        s.depth.test,s.depth.write,s.depth.compare,s.stencil.enabled,s.stencil.twoSided,
        s.stencil.front.compare,s.stencil.front.fail,s.stencil.front.depthFail,s.stencil.front.pass,
        s.stencil.back.compare,s.stencil.back.fail,s.stencil.back.depthFail,s.stencil.back.pass,
        s.stencil.reference,s.stencil.readMask,s.stencil.writeMask,s.blend.enabled,s.blend.separateAlpha,
        s.blend.source,s.blend.destination,s.blend.operation,s.blend.alphaSource,s.blend.alphaDestination,s.blend.alphaOperation,
        s.blend.constantColour,s.blend.colourMask,s.blend.srgbWrite,s.fragment.alphaTest,s.fragment.alphaReference,s.fragment.alphaCompare,
        s.fragment.fogEnabled,s.fragment.fogMode,s.fragment.fogColour,s.fragment.fogStart,s.fragment.fogEnd,s.fragment.fogDensity,s.raster.depthClamp);
}
inline constexpr unsigned PipelineWordCount = std::tuple_size_v<decltype(PipelineFields(std::declval<PipelineState&>()))>;
static_assert(PipelineWordCount==49);
inline auto PipelineWords(const PipelineState& state) {
    std::array<unsigned,PipelineWordCount> words{};unsigned index=0;
    std::apply([&](const auto&... field){((words[index++]=[&]{using T=std::remove_cvref_t<decltype(field)>;if constexpr(std::is_same_v<T,float>)return std::bit_cast<unsigned>(field);else return static_cast<unsigned>(field);}()),...);},PipelineFields(state));
    return words;
}
inline auto PipelineKeyWords(const PipelineState& s) {
    const auto fields=std::tie(s.depth.test,s.raster.fill,s.depth.write,s.blend.source,s.blend.destination,s.raster.cull,s.depth.compare,
        s.blend.enabled,s.stencil.enabled,s.stencil.front.fail,s.stencil.front.depthFail,s.stencil.front.pass,s.stencil.front.compare,
        s.stencil.reference,s.stencil.readMask,s.stencil.writeMask,s.raster.sampleMask,s.blend.colourMask,s.blend.operation,s.raster.slopeBias,
        s.stencil.twoSided,s.stencil.back.fail,s.stencil.back.depthFail,s.stencil.back.pass,s.stencil.back.compare,s.blend.constantColour,
        s.blend.srgbWrite,s.raster.depthBias,s.blend.separateAlpha,s.blend.alphaSource,s.blend.alphaDestination,s.blend.alphaOperation,s.raster.depthClamp);
    std::array<unsigned,std::tuple_size_v<decltype(fields)>> words{};unsigned index=0;
    std::apply([&](const auto&... field){((words[index++]=[&]{using T=std::remove_cvref_t<decltype(field)>;if constexpr(std::is_same_v<T,float>)return std::bit_cast<unsigned>(field);else return static_cast<unsigned>(field);}()),...);},fields);
    return words;
}
inline bool ReadPipelineWords(PipelineState& state, const std::array<unsigned,PipelineWordCount>& words) {
    unsigned index=0;bool valid=true;
    std::apply([&](auto&... field){(([&]{using T=std::remove_cvref_t<decltype(field)>;const auto word=words[index++];if constexpr(std::is_same_v<T,float>)field=std::bit_cast<float>(word);else {if constexpr(std::is_same_v<T,bool>)valid&=word<=1;field=static_cast<T>(word);}}()),...);},PipelineFields(state));
    return valid;
}
inline auto SamplerWords(const SamplerDesc& s) {
    return std::array<unsigned,11>{static_cast<unsigned>(s.addressU),static_cast<unsigned>(s.addressV),static_cast<unsigned>(s.addressW),s.borderColour,
        static_cast<unsigned>(s.magFilter),static_cast<unsigned>(s.minFilter),static_cast<unsigned>(s.mipFilter),std::bit_cast<unsigned>(s.lodBias),s.minimumLod,s.anisotropy,s.srgb};
}

} // namespace nfs::platform::render::gpu
