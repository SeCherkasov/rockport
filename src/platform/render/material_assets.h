#pragma once

#include "platform/render/pipeline_state.h"
#include "platform/render/resources.h"
#include "core/config.h"
#include <cstdint>
#include <span>
#include <string_view>

namespace nfs::platform::render::assets {

enum class ScalarKind { Float, Integer, Boolean };
enum class ParameterKind { Scalar, Vector, Matrix, Texture, Sampler, String };
// Imported mesh/material records retain their file encoding. Only values read
// from those records need decoding; authored constants already use native enums.
struct ScalarBinding {
    std::string_view parameter;
    unsigned component = 0;
    std::uint32_t value = 0;
    ScalarKind kind = ScalarKind::Integer;
};
struct SamplerPropertyBinding {
    gpu::SamplerProperty property;
    ScalarBinding value;
};
struct ParameterDesc {
    std::string_view name, semantic;
    ParameterKind kind;
    ScalarKind scalar;
    unsigned rows, columns, elements;
    bool shared;
    std::span<const std::uint32_t> defaults;
    std::string_view texture;
    std::span<const SamplerPropertyBinding> sampler;
};
// A direct copy from one named material value to a std140 field component.
// The shader's compact layout is independent of source API registers.
struct UniformBinding {
    std::string_view parameter;
    unsigned sourceComponent, destinationComponent;
    ScalarKind kind;
    std::uint32_t defaultValue;
};
struct VertexInput { unsigned usage, index, location; bool optional = false; };
struct TextureBinding { unsigned slot; std::string_view parameter; bool sampler; };
struct PipelineBinding { gpu::PipelineProperty property; ScalarBinding value; };
struct SamplerBinding { unsigned slot; gpu::SamplerProperty property; ScalarBinding value; };
// Scene inputs belong to the draw context, rather than material parameters.
// Components name the ordinary matrix/vector/light fields of that context.
enum class SceneProperty {
    World, View, Projection, TextureTransform, TextureFactor, AmbientColour,
    Lighting, VertexColour, SpecularEnabled, TextureCoordinate, TextureProjection,
    MaterialDiffuse, MaterialAmbient, MaterialSpecular, MaterialEmissive,
    MaterialPower, LightType, LightDiffuse, LightSpecular, LightAmbient,
    LightPosition, LightDirection, LightRange, LightFalloff, LightAttenuation,
    LightTheta, LightPhi, LightEnabled
};
struct SceneBinding {
    SceneProperty property;
    unsigned index, component;
    ScalarBinding value;
};
struct PassDesc {
    std::string_view name;
    unsigned vertexShader, fragmentShader;
    std::span<const PipelineBinding> pipeline;
    std::span<const SamplerBinding> samplers;
    std::span<const TextureBinding> textures;
    std::span<const SceneBinding> scene;
    bool overridesVertexLayout = false;
    SurfaceVertexLayout vertexLayout = SurfaceVertexLayout::PositionColourUv2;
};
struct TechniqueDesc {
    std::string_view name;
    int quality, shadowQuality;
    std::span<const PassDesc> passes;
};
struct MaterialDesc {
    std::string_view name;
    std::span<const ParameterDesc> parameters;
    std::span<const TechniqueDesc> techniques;
};
struct Shader {
    std::span<const std::uint32_t> vulkan, opengl;
    std::span<const VertexInput> inputs;
    unsigned uniformComponents;
    std::span<const UniformBinding> uniforms;
    std::span<const TextureBinding> textures;
};
std::span<const MaterialDesc> Materials();
std::span<const MaterialDesc> XboxMaterials();
enum class XboxMaterialOrigin { Inherited, Replacement, Repurposed, TreatmentGraph };
struct XboxMaterialSource { std::string_view baselineOwner, sourceFile; XboxMaterialOrigin origin; };
std::span<const XboxMaterialSource> XboxMaterialSources();
// Stable owner-specific parameter bank; accepts only an actual PC catalog owner.
// Explicitly inherited owners return baseline; unsupported owners return null.
const MaterialDesc* PreparedXboxMaterialDesc(const MaterialDesc* baseline);
const Shader* PreparedXboxShader(unsigned index);
std::span<const Shader> Shaders();
// Prepared source subset; unavailable profile variants remain gated separately.
std::span<const Shader> XboxShaders();
std::span<const TechniqueDesc> XboxTechniques();
// Explicit semantic phases; camera pre-Z and light-space depth are different passes.
// Alpha phase readiness additionally requires SHADOWMAP_ALPHA_ENABLED/ALPHAMIN.
enum class XboxDepthPhase { PrePass, ShadowOpaque, ShadowAlpha };
const TechniqueDesc* PreparedXboxDepthTechnique(XboxDepthPhase phase);
// Exact source-owned phase for prepared exclusive mesh owners; unknown is null.
const TechniqueDesc* PreparedXboxExclusiveDepthTechnique(const MaterialDesc* material);
// Authored phase for an actual PC catalog owner; inherited/unknown is null.
const TechniqueDesc* PreparedXboxMaterialDepthTechnique(const MaterialDesc* baseline);
// Prepared owner-specific mapping; does not certify profile activation readiness.
const TechniqueDesc* PreparedXboxTechnique(const TechniqueDesc* baseline);
// A missing variant prevents committing an incomplete graphics profile.
const Shader* ProfileShader(unsigned index, GraphicsProfile profile);
// A technique handle remains stable while its prepared pass list changes.
const TechniqueDesc* ProfileTechnique(const TechniqueDesc* baseline, GraphicsProfile profile);

// Backend-owned, state-specific particle modules share the authored material bank.
// Generic input identities remain the existing Vulkan shader words.
enum class XboxParticleModule { Vertex, Fragment, Alpha0Fragment };
std::span<const std::uint32_t> XboxParticleCode(XboxParticleModule module);

unsigned GammaVertex();
unsigned GammaFragment();
unsigned ImmediateVertex();
unsigned ImmediateFragment();

} // namespace nfs::platform::render::assets
