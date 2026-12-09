#include "game/render/shaders/xbox360_parameters.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/shader_catalog.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "game/render/textures/profile_textures.h"
#include "game/string/string.h"
#include "platform/render/native.h"
#include "game/render/postprocess/xbox360_renderer.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/lighting/xbox360_shadow.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/render/postprocess/colour_treatment_renderer.h"
#include "game/runtime/flow/manager.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "platform/render/materials.h"

#include <array>
#include <cstring>

namespace nfs::render {
void* GetTextureInfo_503400(unsigned,int,int);
namespace {
namespace materials = platform::render;
using Words = std::array<unsigned, 4>;

template<class T> T TreatmentValue(const void* treatment, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(treatment) + offset, sizeof(value));
    return value;
}

bool ReadCarTreatment(void* device, xbox360::TreatmentParameters& output) {
    const auto settings = xbox360_environment::ReadXbox360PostprocessSettings();
    xbox360::VisualLookInputs input{};
    input.middleGray = settings.middleGrayValue;
    input.useColourBloomCurve = settings.useColourBloomCurve;
    input.activeTreatment = *reinterpret_cast<const int*>(NFS_AT(data_00901828)) != 0 &&
        ColourTreatmentRenderer::Enabled();
    input.updatePulseParameters = false;
    // ASI 0x1003d050..0x1003d08f checks the option before reading treatment
    // curves. Its disabled branch uses the authored middle gray, not adaptation.
    if (!input.activeTreatment) {
        xbox360::SetVisualLookParameters(output, input);
        return true;
    }
    const void* treatment = VisualTreatment::Publication();
    float adapted;
    if (!treatment || !xbox360::ReadProfileAdaptedLuminance(device, adapted)) return false;
    // RVM producer ASI 0x10034196..0x100341a3: global treatment 0x00982af0,
    // absolute gCarShader 0x1005cb88, updatePulseParameters=false. Reuse the same
    // recovered coefficient/exposure producer as HDR, with the live owner state.
    auto curve = [treatment](unsigned offset) {
        return xbox360::Vector{TreatmentValue<float>(treatment, offset),
            TreatmentValue<float>(treatment, offset + 0x10),
            TreatmentValue<float>(treatment, offset + 0x20),
            TreatmentValue<float>(treatment, offset + 0x30)};
    };
    input.monochromeCurve = curve(0x14);
    input.colourCurve = curve(0x54);
    input.bloomCurve = curve(0xb4);
    input.colourTint = {TreatmentValue<float>(treatment, 0xa0),
        TreatmentValue<float>(treatment, 0xa4), TreatmentValue<float>(treatment, 0xa8), 0};
    input.monochromeAmount = TreatmentValue<float>(treatment, 0x90);
    input.colourAmount = TreatmentValue<float>(treatment, 0x94);
    input.desaturation = TreatmentValue<float>(treatment, 0x98);
    input.brightnessPulse = TreatmentValue<float>(treatment, 0x174);
    input.vignettePulse = TreatmentValue<float>(treatment, 0x17c);
    input.adaptedLuminance = adapted;
    xbox360::SetVisualLookParameters(output, input);
    return true;
}

bool ReadFogDistanceScale(unsigned& word) {
    const auto* sky = ReadVolatileSkyLightingState();
    if (!sky) return false;
    // ASI Update 0x1003bda4 loads [0x009B392C]; 0x1003be0d loads its
    // +0xa0 word, copied unchanged to scattering+0x50 at 0x1003beb6.
    std::memcpy(&word, reinterpret_cast<const unsigned char*>(sky) + 0xa0, sizeof(word));
    return true;
}

void WriteFloat(materials::Material* material, materials::MaterialParameter* parameter,
                unsigned word, unsigned& issues) {
    if (parameter && materials::MaterialSetFloatWords(material, parameter, word) < 0)
        issues |= ParameterWriteFailed;
}
}  // namespace

unsigned PublishXbox360Parameters(ShaderBase& shader, void* device) {
    auto* material = shader.material;
    if (!material) return ParameterWriteFailed;
    unsigned issues = 0;
    // Select the current owner's bank each time; only immutable handles are prepared.
    const auto* parameters = materials::native::XboxMaterialParameterHandles(material);
    if (auto* brightness=parameters->standardBrightness) {
        // ASI10034da5..10034db2 calls MWShader::SetGlobalFloat, whose loop at
        // 1003747e..100374b4 updates STANDARD_BRIGHTNESS in every effect, including
        // frontend standard.fx. This is not a sky-only member parameter.
        // The CCTV grade clips skin highlights with the normal 2x scene gain.
        // Overlay 3 is BUSTED_OVERLAY.fng; format 2 is the skinned character pass.
        const bool arrestCharacter = shader.formatIndex == 2u &&
            camera::CurrentCameraTrackDisplayState().overlaySelection == 3u;
        WriteFloat(material, brightness, arrestCharacter ? 0x3f800000u : 0x40000000u, issues);
    }
    if (auto* mip = parameters->mipMapBias) {
        // InitD3D 0x100359c2..0x100359e2 publishes MIPMAPBIAS globally via
        // MWShader::SetGlobalFloat (0x10037470), not just to the sky material.
        const unsigned quality = *reinterpret_cast<const unsigned*>(NFS_AT(data_00901818));
        WriteFloat(material, mip, quality == 2 ? 0xbe800000u : 0xbfc00000u, issues);
    }
    if (auto* fog = parameters->fogDistanceScale) {
        // InitParams 0x10037e7c..0x10037e8f resolves FOG_DISTANCE_SCALE to
        // MWShader+0x1b4; the common writer 0x100315d4..0x100315f1 copies
        // scattering+0x50 to that handle for the current material owner.
        unsigned word;
        if (ReadFogDistanceScale(word)) WriteFloat(material, fog, word, issues);
        else issues |= MissingFogDistanceScale;
    }
    if (auto* params = parameters->params) {
        // ASI10038624..10038646 binds lightmaterials/treeleaves;
        //10034f30..10034fbb copies its four fields in this order.
        const auto* words=xbox360_environment::TreeMaterialWords();
        if (!words || materials::MaterialSetVector(material, params, words->data()) < 0)
            issues |= ParameterWriteFailed;
    }
    if (auto* rvm = parameters->rvmWorldBrightness) {
        // ASI 0x1003431c..0x1003432a writes 0x3fb33333 through absolute 0x1005cc30
        // (gCarShader+0xa8). Do not substitute the ordinary world brightness.
        WriteFloat(material, rvm, 0x3fb33333u, issues);
        // ASI 0x10035037..0x10035061 and 0x1003508f..0x100350b9 publish the same
        // bool to gCarShader+0xf8 and gCarNormalMapShader+0xf8 from GameFlow+0x20.
        const unsigned flow = game::GameFlowManager::Current().state;
        if (auto* shadow = parameters->doCarShadowMap)
            if (materials::MaterialSetInt(material, shadow, flow == 6 || flow == 4 || flow == 5) < 0)
                issues |= ParameterWriteFailed;
        xbox360::TreatmentParameters treatment{};
        if (!ReadCarTreatment(device, treatment)) issues |= MissingCarTreatment;
        else {
            // InitParams 0x10037750: Desaturation+0xd4, CombinedBrightness+0x70,
            // Coeffs0..3+0x78/0x7c/0x80/0x84; setter 0x1003dcde..0x1003dd6f.
            auto write = [&](materials::MaterialParameter* parameter, float value) {
                unsigned word;
                std::memcpy(&word, &value, sizeof(word));
                WriteFloat(material, parameter, word, issues);
            };
            write(parameters->desaturation, treatment.visual.z);
            write(parameters->combinedBrightness, treatment.visual.w);
            for (unsigned j = 0; j < 4; ++j)
                if (auto* coefficient = parameters->coefficients[j])
                    if (materials::MaterialSetVector(material, coefficient, &treatment.curveCoeffs[j]) < 0)
                        issues |= ParameterWriteFailed;
        }
    }
    // Car and carnormalmap use the normal volume (ASI 0x1003596c/0x100359ad).
    // Grass is intentionally excluded from this first producer batch.
    const auto* drawParameters = materials::MaterialDrawParameterHandles(material);
    if (drawParameters->metallicScale || drawParameters->specularHotSpot) {
        if (auto* volume = parameters->volumeMapTexture) {
            void* texture = xbox360::NormalVolumeTexture(device);
            if (!texture) issues |= MissingVolumeTexture;
            else if (materials::MaterialSetTexture(material, volume, texture) < 0)
                issues |= ParameterWriteFailed;
        }
    }
    return issues;
}

unsigned PublishXbox360FrontendParameters(void* device) {
    if (materials::native::ActiveGraphicsProfile(device) != GraphicsProfile::Xbox360) return 0;
    // ASI100398d2 hooks FE transform site006e6fb7 to1002e9a0. Its setup
    // updates exactly gFE/gFEMask/gWorldPrelit: DiffuseColour=1004cbd0 (ones),
    // FEMaskMap=BASEPOLY (lookup with source fallback1), Brightness=2.
    // These are FE-phase writes, not effect defaults or world-draw lighting.
    const unsigned key=str::Hash("BASEPOLY");
    void* record=GetTextureInfo_503400(key,1,0);
    record=ResolveProfileTexture(key,record);
    void* texture=nullptr;
    if (record) {
        const void* platform;
        std::memcpy(&platform,record,sizeof(platform));
        if (platform) std::memcpy(&texture,static_cast<const unsigned char*>(platform)+0x18,sizeof(texture));
    }
    unsigned issues=0;
    constexpr Words white{0x3f800000u,0x3f800000u,0x3f800000u,0x3f800000u};
    for (unsigned index=0;index<ShaderRegistry::SlotCount;++index) {
        const char* name=ShaderCatalog::MaterialName(index);
        if (!name || (std::strcmp(name,"fe") && std::strcmp(name,"fe_mask") && std::strcmp(name,"worldprelit"))) continue;
        auto* shader=ShaderRegistry::Read(index);
        if (!shader || !shader->material) { issues|=ParameterWriteFailed;continue; }
        auto* material=shader->material;
        const auto* parameters=materials::MaterialFrontendParameterHandles(material);
        auto* diffuse=parameters->diffuseColour;
        auto* mask=parameters->maskMap;
        auto* brightness=parameters->brightness;
        if (!diffuse || !mask || !brightness || !texture) { issues|=ParameterWriteFailed;continue; }
        if (materials::MaterialSetVector(material,diffuse,white.data())<0 ||
            materials::MaterialSetTexture(material,mask,texture)<0 ||
            materials::MaterialSetFloatWords(material,brightness,0x40000000u)<0)
            issues|=ParameterWriteFailed;
    }
    return issues;
}

long BeginMaterialWithXbox360Parameters(materials::Material* material, unsigned* passes, unsigned flags) {
    void* const device = *reinterpret_cast<void**>(NFS_AT(bss_00982BDC));
    if (material && materials::native::ActiveGraphicsProfile(device) == GraphicsProfile::Xbox360) {
        auto* shader = *reinterpret_cast<ShaderBase**>(NFS_AT(bss_00982C80));
        if (!shader || shader->material != material) {
            shader = nullptr;
            for (unsigned index=0;index<ShaderRegistry::SlotCount;++index) {
                auto* candidate = ShaderRegistry::Read(index);
                if (candidate && candidate->material == material) { shader = candidate; break; }
            }
        }
        // Private postprocess materials have their own resource/parameter owner.
        // Only a proven ShaderBase identity enters the common game publisher.
        if (shader) {
            if (PublishXbox360Parameters(*shader,device) != 0)
                profiles::FailGraphicsProfileRuntime(device,"inline material parameter producer failed");
            // Queued world draws bind their shader directly, bypassing
            // ShaderExecution::Begin. They need the same depth-phase choice.
            const long phase = materials::SelectPreparedProfileDepthTechnique(
                material,xbox360_shadow::DepthPassActive());
            if (phase < 0) return phase;
        }
    }
    return materials::BeginMaterial(material,passes,flags);
}

unsigned Xbox360ParameterReadiness(void* device) {
    unsigned issues = 0;
    // The supplied treeleaves fields are compiled profile data, as grassmap is;
    // they do not depend on the PC database containing the added VLT class.
    unsigned fog;
    if (!ReadFogDistanceScale(fog)) issues |= MissingFogDistanceScale;
    if (!xbox360::NormalVolumeTexture(device)) issues |= MissingVolumeTexture;
    xbox360::TreatmentParameters treatment{};
    if (!ReadCarTreatment(device, treatment)) issues |= MissingCarTreatment;
    return issues;
}
}  // namespace nfs::render
