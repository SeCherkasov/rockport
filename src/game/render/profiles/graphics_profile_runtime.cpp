#include "game/render/profiles/graphics_profile_runtime.h"
#include "game/render/postprocess/xbox360_renderer.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/lighting/xbox360_light_materials.h"
#include "game/render/shaders/xbox360_parameters.h"
#include "game/render/shaders/xbox360_exclusive.h"
#include "game/render/shaders/xbox360_material_parameters.h"
#include "game/render/shaders/xbox360_weather_parameters.h"
#include "game/render/scene/xbox360_geometry_overlay.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/device/render_state.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/textures/frontend_textures.h"
#include "platform/render/native.h"
#include "core/log.h"
#include "core/paths.h"

#include <array>

namespace nfs::render::profiles {
namespace {
namespace native = platform::render::native;
using State = native::ProfilePreparation;

// The game publishes one native rendering device. This is only a deferred
// notification token, never a retained handle or a resource owner.
void* rollbackDevice = nullptr;

bool Commit(void* device, GraphicsProfile profile) {
    if (profile == GraphicsProfile::Xbox360) {
        const auto* xenonKeys=xbox360_environment::XenonParticleResourceKeys();
        // Recheck every producer before the sole publication side effect.
        if (!native::XboxGammaReady(device) ||
            !xbox360::LightMaterialsReady() || !xbox360::ProfileTargetsReady(device) ||
            Xbox360ParameterReadiness(device) != 0 ||
            Xbox360MaterialParameterReadiness() != 0 ||
            xbox360_weather_parameters::UnresolvedParameterMask(device) != 0 ||
            xbox360_environment::Xbox360EnvironmentReadiness() != 0 ||
            xbox360::ExclusiveGeometryReadiness() != 0 ||
            ProfileTexturesState() != ProfileTextureState::Ready ||
            !FrontendTextures::PrepareProfileCubes(device) || !xenonKeys ||
            !ResolvePreparedProfileTexture((*xenonKeys)[2],nullptr)) return false;
        if (!SetProfileTexturesActive(true)) return false;
    } else if (!SetProfileTexturesActive(false)) {
        return false;
    }
    if (profile != GraphicsProfile::Xbox360) RestoreXbox360NisInputs();
    xbox360_environment::RefreshProfileLightFlareParameters(profile);
    // Stable shader/record pointers survive the profile transaction. Their
    // old binding-cache hit must not skip the new named material producers.
    RenderState::ResetBindingCache();
    FrameMatrices::Invalidate();
    return true;
}
}  // namespace

State PrepareGraphicsProfileRuntime(void* device, GraphicsProfile profile) {
    if (device == nullptr) return State::Failed;
    if (profile != GraphicsProfile::Xbox360) return State::Ready;
    xbox360_weather_parameters::ResetInactiveObservations(device);

    {
        std::array<char,4096> environment{};
        PathNextToModule("assets/profiles/xbox360/environment.bin",environment.data(),environment.size());
        if (!xbox360_environment::PrepareEnvironmentResources(environment.data())) {
            LogWarn("Xbox profile environment resource is missing or invalid");
            return State::Failed;
        }
    }

    {
        if (!native::PrepareXboxGamma(device)) {
            LogWarn("Xbox profile gamma shader preparation failed");
            return State::Failed;
        }
    }

    {
        std::array<char,4096> materials{};
        PathNextToModule("assets/profiles/xbox360/lightmaterials.bin",materials.data(),materials.size());
        if(!xbox360::PrepareLightMaterials(materials.data())) {
            LogWarn("Xbox profile light material resource is missing or invalid");
            return State::Failed;
        }
    }

    const auto targets = xbox360::PrepareProfileTargets(device);
    if (targets != State::Ready) return targets;
    if (!xbox360::ProfileTargetsReady(device)) return State::Failed;
    {
        std::array<char,4096> geometry{};
        PathNextToModule("assets/profiles/xbox360/geometry.delta",
                         geometry.data(),geometry.size());
        if (!xbox360::PrepareGeometryOverlay(geometry.data())) {
            LogWarn("Xbox profile geometry delta is missing or invalid");
            return State::Failed;
        }
    }
    const auto textureState = ProfileTexturesState();
    if (textureState == ProfileTextureState::Empty || textureState == ProfileTextureState::Failed) {
        std::array<char,4096> metadata{}, pack{};
        PathNextToModule("assets/profiles/xbox360/TexWizardX360/shader-resources.json",
                         metadata.data(),metadata.size());
        PathNextToModule("assets/profiles/xbox360/TexWizardX360/textures.bin",
                         pack.data(),pack.size());
        if (!PrepareProfileTextures(metadata.data(),pack.data())) {
            LogWarn("Xbox profile texture resource preparation failed");
            return State::Failed;
        }
    }
    {
        std::array<char,4096> metadata{}, pack{};
        PathNextToModule("assets/profiles/xbox360/XBOX360_SUPPLEMENTAL.json",metadata.data(),metadata.size());
        PathNextToModule("assets/profiles/xbox360/XBOX360_SUPPLEMENTAL.TPK",pack.data(),pack.size());
        if (!PrepareSupplementalProfileTextures(metadata.data(),pack.data())) {
            LogWarn("Xbox supplemental texture resource preparation failed");
            return State::Failed;
        }
    }
    {
        std::array<char,4096> metadata{}, pack{};
        PathNextToModule("assets/profiles/xbox360/XBOX360_FRONTEND.json",metadata.data(),metadata.size());
        PathNextToModule("assets/profiles/xbox360/XBOX360_FRONTEND.TPK",pack.data(),pack.size());
        if (!PrepareSupplementalProfileTextures(metadata.data(),pack.data())) {
            LogWarn("Xbox frontend cubemap texture preparation failed");
            return State::Failed;
        }
    }
    {
        std::array<char,4096> metadata{},pack{};
        PathNextToModule("assets/profiles/xbox360/XBOX360_XENON.json",metadata.data(),metadata.size());
        PathNextToModule("assets/profiles/xbox360/XBOX360_XENON.TPK",pack.data(),pack.size());
        if(!PrepareSupplementalProfileTextures(metadata.data(),pack.data())) {
            LogWarn("Xbox Xenon particle atlas preparation failed");
            return State::Failed;
        }
    }
    switch (ProfileTexturesState()) {
    case ProfileTextureState::Ready: break;
    case ProfileTextureState::Loading: return State::Pending;
    default:
        LogWarn("Xbox profile texture mappings are not fully resident");
        return State::Failed;
    }
    const auto* xenonKeys=xbox360_environment::XenonParticleResourceKeys();
    if(!xenonKeys || !ResolvePreparedProfileTexture((*xenonKeys)[2],nullptr)) {
        LogWarn("Xbox Xenon particle atlas mapping is not resident");
        return State::Failed;
    }
    if (!FrontendTextures::PrepareProfileCubes(device)) {
        LogWarn("Xbox frontend cubemap faces are missing or invalid");
        return State::Failed;
    }

    // Texture-dependent producers can only be checked after private packs have
    // completed their ordinary asynchronous load. A pending pack must get a
    // chance to load before its missing bindings reject the transaction.
    const auto materialTextures=xbox360::PrepareProfileMaterialTextures(device);
    if(materialTextures!=State::Ready) return materialTextures;
    const unsigned parameterIssues = Xbox360ParameterReadiness(device);
    const unsigned materialIssues = Xbox360MaterialParameterReadiness();
    const unsigned weatherIssues = xbox360_weather_parameters::UnresolvedParameterMask(device);
    const unsigned environmentIssues = xbox360_environment::Xbox360EnvironmentReadiness();
    const unsigned geometryIssues = xbox360::ExclusiveGeometryReadiness();
    if (parameterIssues != 0 || materialIssues != 0 || weatherIssues != 0 || environmentIssues != 0 || geometryIssues != 0) {
        LogWarn("Xbox profile preparation has unresolved producers: global=0x%x material=0x%x weather=0x%x environment=0x%x geometry=0x%x",
            parameterIssues,materialIssues,weatherIssues,environmentIssues,geometryIssues);
        return State::Failed;
    }
    return State::Ready;
}

void FailGraphicsProfileRuntime(void* device, const char* reason) {
    if (device == nullptr || native::ActiveGraphicsProfile(device) != GraphicsProfile::Xbox360)
        return;
    if (rollbackDevice != device)
        LogWarn("Xbox profile render failed; rollback scheduled: %s",reason ? reason : "unspecified");
    rollbackDevice = device;
}

bool PrepareGraphicsProfileFrame(void* device) {
    if (native::SetGraphicsProfileCallbacks(device,&PrepareGraphicsProfileRuntime,&Commit) < 0) {
        LogError("Graphics profile coordinator registration failed");
        return false;
    }
    if (native::ActiveGraphicsProfile(device) != GraphicsProfile::Xbox360) {
        // A recreated device starts in PC even if the previous device ended in
        // Xbox. This also cancels an overlay before any new scene preparation.
        SetProfileTexturesActive(false);
        RestoreXbox360NisInputs();
        rollbackDevice = nullptr;
    } else if (ConfiguredGraphicsProfile() == GraphicsProfile::Xbox360 &&
               PrepareGraphicsProfileRuntime(device,GraphicsProfile::Xbox360) != State::Ready) {
        FailGraphicsProfileRuntime(device,"active producers are no longer ready");
    }
    if (rollbackDevice == device) {
        // Respect an explicit newer PC/Enhanced selection made after the
        // failed frame; only the still-requested Xbox selection is restored.
        if (ConfiguredGraphicsProfile() == GraphicsProfile::Xbox360 &&
            !SaveGraphicsProfile(GraphicsProfile::PC)) {
            LogError("Cannot save graphics profile rollback; frame deferred");
            return false;
        }
        rollbackDevice = nullptr;
    }
    return true;
}
}  // namespace nfs::render::profiles
