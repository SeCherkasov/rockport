#include "game/render/lighting/xbox360_shadow.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/shaders/xbox360_grass_textures.h"
#include "game/render/shaders/xbox360_water_parameters.h"
#include "game/render/shaders/xbox360_material_parameters.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/shaders/xbox360_weather_parameters.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/device/render_state.h"
#include "platform/render/materials.h"
#include "platform/render.h"
#include "platform/render/native.h"
#include "core/original_data/shared/objects.h"

#include <cstring>

namespace nfs::render {
namespace {
namespace materials = platform::render;
bool dynamicEnvironmentActive = false;

template<class T> T Read(const void* source, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(source) + offset, sizeof(value));
    return value;
}

// ASI10053b30..10053e5f: 102 solid-key/float pairs, searched in source
// order at100320f0. Keep the repeated5323a801 entry and first-match semantics.
// ASI10053e64 starts at1 and is retained when a draw has no solid.
float ambientBrightnessScale = 1.0f;

unsigned AmbientScaleWord(unsigned solidKey, unsigned diffuseKey) {
    return xbox360_environment::AmbientScaleWord(solidKey,diffuseKey);
}

void Float(materials::Material* material, materials::MaterialParameter* parameter, unsigned word, unsigned& issues) {
    if (parameter)
        if (materials::MaterialSetFloatWords(material, parameter, word) < 0)
            issues |= MaterialParameterWriteFailed;
}
void Integer(materials::Material* material, materials::MaterialParameter* parameter, unsigned word, unsigned& issues) {
    if (parameter)
        if (materials::MaterialSetInt(material, parameter, word) < 0)
            issues |= MaterialParameterWriteFailed;
}

void ShadowColour(materials::Material* material, materials::MaterialParameter* parameter, unsigned& issues) {
    if (!parameter) return;
    // The shadow-volume filter has a different ShadowColour with a different
    // source. Only the car CARSHADOWCOLOUR contract uses this sky vector.
    // ASI 0x100350e9..0x10035104 initializes sky+0x50 after the hooked
    // constructor call at 0x00770f3e. Stock sky leaves that gap untouched.
    // Resolve the external profile value here so live PC -> Xbox switching
    // also works with a sky created before the profile was selected.
    const auto* words = xbox360_environment::CarShadowColourWords();
    if (!words) { issues |= MissingMaterialSky; return; }
    if (materials::MaterialSetVector(material,parameter,words->data()) < 0)
        issues |= MaterialParameterWriteFailed;
}
}  // namespace

unsigned PublishXbox360LightMaterialParameters(ShaderBase& shader, const void* lighting) {
    auto* material = shader.material;
    if (!material) return MaterialParameterWriteFailed;
    unsigned issues = 0;
    const auto* parameters = materials::MaterialDrawParameterHandles(material);
    ShadowColour(material,parameters->carShadowColour,issues);
    const bool metallic = parameters->metallicScale != nullptr;
    const bool hotspot = parameters->specularHotSpot != nullptr;
    if (!metallic && !hotspot) return issues;
    // SetXenonLightMaterial enters its metallic/specular block only for
    // native car formats 4 and 26 (0x10030da9..0x10030db7).
    if (!lighting || (shader.formatIndex != 4 && shader.formatIndex != 26))
        return issues | MissingMaterialLighting;
    // ASI SetXenonLightMaterial 0x10030f26..0x10030f3a, handle +0x110
    // registered as METALLICSCALE at InitParams 0x10037aef..0x10037b05.
    if (metallic) Float(material,parameters->metallicScale,Read<unsigned>(lighting,0xa0),issues);
    if (hotspot) {
        const void* sky = ReadVolatileSkyLightingState();
        if (!sky) issues |= MissingMaterialSky;
        else {
            // 0x10030dde / 0x10030efa: SSE scalar product narrowed before
            // SetFloat at 0x10030f41..0x10030f56 (SPECULARHOTSPOT +0x114).
            volatile float value = Read<float>(sky,0x60) * Read<float>(lighting,0xa4);
            unsigned word;
            const float narrowed = value;
            std::memcpy(&word,&narrowed,sizeof(word));
            Float(material,parameters->specularHotSpot,word,issues);
        }
    }
    return issues;
}

unsigned Xbox360EnvironmentColourMask(bool dynamicEnvironment, unsigned diffuseKey) {
    if (!dynamicEnvironment) return 15u; // ASI100316a5: ordinary main phase.
    for (unsigned key : xbox360_environment::EnvironmentBloomTextures())
        if (key == diffuseKey) return 15u;
    return 7u; // ASI100316c6: dynamic cube preserves destination alpha.
}

bool Xbox360DynamicEnvironmentActive() { return dynamicEnvironmentActive; }

ScopedXbox360DynamicEnvironment::ScopedXbox360DynamicEnvironment(void* device)
    : device_(platform::render::native::ActiveGraphicsProfile(device) == GraphicsProfile::Xbox360 ? device : nullptr),
      previous_(dynamicEnvironmentActive) {
    if (device_) dynamicEnvironmentActive = true;
}
ScopedXbox360DynamicEnvironment::~ScopedXbox360DynamicEnvironment() {
    if (!device_) return;
    dynamicEnvironmentActive = previous_;
    // The following ordinary main phase has source COLORWRITEENABLE=15.
    platform::render::SetPipelineProperty(device_, platform::render::gpu::PipelineProperty::ColourMask, 15u);
}

unsigned PublishXbox360TextureMaterialParameters(ShaderBase& shader, const void* texture) {
    auto* material = shader.material;
    if (!material) return MaterialParameterWriteFailed;
    unsigned issues = 0;
    const auto* parameters = materials::MaterialDrawParameterHandles(material);
    void* const device = Read<void*>(reinterpret_cast<const void*>(NFS_AT(bss_00982BDC)),0u);
    if (platform::render::native::ActiveGraphicsProfile(device) == GraphicsProfile::Xbox360) {
        const unsigned key = texture ? Read<unsigned>(texture,0x24) : 0u;
        const unsigned mask = Xbox360EnvironmentColourMask(dynamicEnvironmentActive,key);
        // ColorWriteMode is an integer ColourMask binding in the material catalog.
        // Publish it too: CommitMaterial reapplies the authored pass bindings.
        Integer(material,parameters->colorWriteMode,mask,issues);
        if (platform::render::SetPipelineProperty(device,
                platform::render::gpu::PipelineProperty::ColourMask,mask) < 0)
            issues |= MaterialParameterWriteFailed;
    }
    if (parameters->baseAddressU || parameters->baseAddressV) {
        if (!texture) issues |= MissingMaterialTexture;
        else {
            // ASI 0x1003133a..0x10031379 / 0x1003143b..0x1003148f:
            // original D3DTADDRESS_WRAP=1, CLAMP=3, from record+0x4f bits.
            // Material sampler bindings use our typed enum (Repeat=0, Clamp=2),
            // not those SDK values; preserve the choice across that layout delta.
            const unsigned mode = Read<unsigned char>(texture,0x4f);
            using Address = platform::render::gpu::AddressMode;
            Integer(material,parameters->baseAddressU,static_cast<unsigned>(mode & 1u ? Address::Repeat : Address::Clamp),issues);
            Integer(material,parameters->baseAddressV,static_cast<unsigned>(mode & 2u ? Address::Repeat : Address::Clamp),issues);
        }
    }
    ShadowColour(material,parameters->carShadowColour,issues);
    if (xbox360_shadow::PublishXbox360ShadowParameters(shader,texture) != 0)
        issues |= MissingShadowMapProducer;
    // ASI10031854/10031859 admits world-normal3 and grass-normal25.
    // Supplied grass.fx names its selector IS_PARALLEX_MAPPED, whereas
    // worldnormalmap.fx names it IsParallexMapped with that semantic.
    auto* parallaxParameter = shader.formatIndex == 25
        ? parameters->grassParallexMapped : parameters->isParallexMapped;
    if ((shader.formatIndex == 3 || shader.formatIndex == 25) &&
        parallaxParameter) {
        // ASI 0x10031864..0x100318cd uses [0x00982cb8], the normal
        // texture record, not the diffuse record and not its overlay alias.
        const void* normal = RenderState::BindingCache().secondInput;
        if (normal) {
            const unsigned key = Read<unsigned>(normal,0x24);
            unsigned enabled = 0;
            for (unsigned candidate : xbox360_environment::ParallaxNormalMaps())
                if (candidate == key) { enabled = 1; break; }
            Integer(material,parallaxParameter,enabled,issues);
        }
        // A missing normal record skips the write in the ASI as well.
    }
    const unsigned weather = xbox360_weather_parameters::PublishRoadWeather(*material) |
        xbox360_weather_parameters::PublishReflectionMask(*material);
    if (weather & xbox360_weather_parameters::MissingMiscMap1)
        issues |= MissingMaterialTexture;
    if (weather & (xbox360_weather_parameters::MissingSurfaceReflection |
                   xbox360_weather_parameters::MissingRainIntensity))
        issues |= MissingSurfaceReflectionProducer;
    if (weather & xbox360_weather_parameters::ParameterWriteFailed)
        issues |= MaterialParameterWriteFailed;
    if (xbox360::PublishGrassDrawTextures(shader,texture) != 0)
        issues |= MissingMaterialTexture;
    if (xbox360::PublishWaterDrawTextures(shader) != 0)
        issues |= MissingMaterialTexture;
    return issues;
}

unsigned PublishXbox360DrawAmbientParameters(ShaderBase& shader, const void* solid,
                                               const void* diffuse) {
    auto* material = shader.material;
    if (!material) return MaterialParameterWriteFailed;
    if (solid) {
        const unsigned solidKey = Read<unsigned>(solid,0x10);
        if (solidKey == 0x0cfa7606u && !diffuse) return MissingMaterialTexture;
        const unsigned diffuseKey = diffuse ? Read<unsigned>(diffuse,0x24) : 0u;
        const unsigned scaleWord = AmbientScaleWord(solidKey,diffuseKey);
        std::memcpy(&ambientBrightnessScale,&scaleWord,sizeof(scaleWord));
    }
    auto* parameter = materials::MaterialDrawAmbientParameter(material);
    if (!parameter) return 0;
    const void* sky = ReadVolatileSkyLightingState();
    if (!sky) return MissingMaterialSky;
    // Queued hook006e03e1 -> ASI10031fc0 receives record+24. Its solid is
    // [params-1c], diffuse is[params], and Ambient is MWShader+108 (InitParams
    //10037abe..10037ad9, AMBIENTCOLOUR). At1003231d..10032351 only RGB is
    // multiplied with scalar SSE rounding; alpha from sky+3c stays unchanged.
    unsigned words[4];
    std::memcpy(words,static_cast<const unsigned char*>(sky)+0x30,sizeof(words));
    for (unsigned channel = 0; channel < 3; ++channel) {
        float source;
        std::memcpy(&source,&words[channel],sizeof(source));
        volatile float rounded = source * ambientBrightnessScale;
        const float value = rounded;
        std::memcpy(&words[channel],&value,sizeof(value));
    }
    return materials::MaterialSetVector(material,parameter,words) < 0
        ? MaterialParameterWriteFailed : 0u;
}

unsigned Xbox360MaterialParameterReadiness() {
    return (xbox360_environment::EnvironmentResourcesReady() ? 0u : MissingMaterialResource) |
        (xbox360_shadow::Xbox360ShadowReadiness() != 0 ? MissingShadowMapProducer : 0u) |
        (xbox360_weather_parameters::RoadWeatherReady() ? 0u : MissingSurfaceReflectionProducer);
}
}  // namespace nfs::render
