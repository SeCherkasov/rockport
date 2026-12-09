#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/render/device/render_settings_policy.h"
#include "game/render/device/native_depth_of_field_policy.h"
#include "game/frontend/settings/live_display_settings.h"
#include "game/render/device/resources.h"
#include "game/render/device/adapter_tuning_table.h"
#include "game/render/shaders/shader_registry.h"
#include "platform/imports.h"
#include "platform/resolutions.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/copy.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <cstdint>

namespace nfs::render {
namespace {

struct RenderCapabilities {
    std::int32_t carEnvironmentMap;
    std::int32_t carEnvironmentMapUpdate;
    std::int32_t unk_08;
    std::int32_t unk_0c;
    std::int32_t unk_10;
    std::int32_t unk_14;
    std::int32_t unk_18;
    std::int32_t roadReflection;
    std::int32_t unk_20;
    std::int32_t motionBlur;
    std::int32_t unk_28;
    std::int32_t unk_2c;
    std::int32_t unk_30;
    std::int32_t particleSystem;
    std::int32_t unk_38;
    std::int32_t worldLod;
    std::int32_t carLod;
    std::int32_t overBright;
    std::int32_t unk_48;
    std::int32_t unk_4c;
    std::int32_t fullScreenAntialiasing;
    std::int32_t unk_54;
    std::int32_t rain;
    std::int32_t unk_5c;
    ::nfs::copy::Data_009018A0 textureFiltering;
    std::int32_t unk_6c;
    std::int32_t visualTreatment;
    std::int32_t unk_74;
    std::int32_t shadowDetail;
};

static_assert(sizeof(RenderCapabilities) == 0x7c);
static_assert(sizeof(::nfs::copy::Data_009018A0) == 0x0c);
static_assert(offsetof(::nfs::copy::Data_009018A0, field_00) == 0x00);
static_assert(offsetof(::nfs::copy::Data_009018A0, unk_04) == 0x04);
static_assert(offsetof(::nfs::copy::Data_009018A0, unk_08) == 0x08);

alignas(16) constinit RenderCapabilities NFS_COPY_NAME(renderCapabilities) = {
    .carEnvironmentMap = 0,
    .carEnvironmentMapUpdate = 0,
    .unk_08 = 1,
    .unk_0c = 0,
    .unk_10 = 0,
    .unk_14 = 0,
    .unk_18 = 1,
    .roadReflection = 0,
    .unk_20 = 0,
    .motionBlur = 1,
    .unk_28 = 0,
    .unk_2c = 1,
    .unk_30 = 1,
    .particleSystem = 1,
    .unk_38 = 0,
    .worldLod = 0,
    .carLod = 0,
    .overBright = 0,
    .unk_48 = 0,
    .unk_4c = 0,
    .fullScreenAntialiasing = 0,
    .unk_54 = 1,
    .rain = 1,
    .unk_5c = 1,
    .textureFiltering = {0, {}, 1u},
    .unk_6c = 0,
    .visualTreatment = 0,
    .unk_74 = 0,
    .shadowDetail = 0,
};

// Frontend, shader and resource clients still use these labels for individual
// words. In particular A0 retains its packed three-word view.
#define RENDER_CAPABILITY_ALIAS(name, field, offset) \
    static_assert(offsetof(RenderCapabilities, field) == offset); \
    NFS_COPY_ALIAS(name, renderCapabilities, offset)
static_assert(offsetof(RenderCapabilities, carEnvironmentMap) == 0x00);
RENDER_CAPABILITY_ALIAS(data_00901844, carEnvironmentMapUpdate, 0x04);
RENDER_CAPABILITY_ALIAS(data_00901848, unk_08, 0x08);
RENDER_CAPABILITY_ALIAS(data_0090184C, unk_0c, 0x0c);
RENDER_CAPABILITY_ALIAS(data_00901850, unk_10, 0x10);
RENDER_CAPABILITY_ALIAS(data_00901854, unk_14, 0x14);
RENDER_CAPABILITY_ALIAS(data_00901858, unk_18, 0x18);
RENDER_CAPABILITY_ALIAS(data_0090185C, roadReflection, 0x1c);
RENDER_CAPABILITY_ALIAS(data_00901860, unk_20, 0x20);
RENDER_CAPABILITY_ALIAS(data_00901864, motionBlur, 0x24);
RENDER_CAPABILITY_ALIAS(data_00901868, unk_28, 0x28);
RENDER_CAPABILITY_ALIAS(data_0090186C, unk_2c, 0x2c);
RENDER_CAPABILITY_ALIAS(data_00901870, unk_30, 0x30);
RENDER_CAPABILITY_ALIAS(data_00901874, particleSystem, 0x34);
RENDER_CAPABILITY_ALIAS(data_00901878, unk_38, 0x38);
RENDER_CAPABILITY_ALIAS(data_0090187C, worldLod, 0x3c);
RENDER_CAPABILITY_ALIAS(data_00901880, carLod, 0x40);
RENDER_CAPABILITY_ALIAS(data_00901884, overBright, 0x44);
RENDER_CAPABILITY_ALIAS(data_00901888, unk_48, 0x48);
RENDER_CAPABILITY_ALIAS(data_0090188C, unk_4c, 0x4c);
RENDER_CAPABILITY_ALIAS(data_00901890, fullScreenAntialiasing, 0x50);
RENDER_CAPABILITY_ALIAS(data_00901894, unk_54, 0x54);
RENDER_CAPABILITY_ALIAS(data_00901898, rain, 0x58);
RENDER_CAPABILITY_ALIAS(data_0090189C, unk_5c, 0x5c);
RENDER_CAPABILITY_ALIAS(data_009018A0, textureFiltering, 0x60);
RENDER_CAPABILITY_ALIAS(data_009018AC, unk_6c, 0x6c);
RENDER_CAPABILITY_ALIAS(data_009018B0, visualTreatment, 0x70);
RENDER_CAPABILITY_ALIAS(data_009018B4, unk_74, 0x74);
RENDER_CAPABILITY_ALIAS(data_009018B8, shadowDetail, 0x78);
#undef RENDER_CAPABILITY_ALIAS

RenderCapabilities& CapabilityLimits() {
    return renderCapabilities;
}

template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> T Read(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}
}

std::int32_t& RenderSettingsPolicy::CarEnvironmentMapLimit() {
    return CapabilityLimits().carEnvironmentMap;
}

namespace {

// Signed limits retain the original comparison for opaque settings words.
void KeepTheLower(int value, unsigned& target) {
    if (value < __builtin_bit_cast(int, target)) {
        target = static_cast<unsigned>(value);
    }
}

void ClampDisplaySettings(frontend::DisplaySettings& settings, bool normalizeResolution) {
    auto& capabilities = CapabilityLimits();
    KeepTheLower(capabilities.carEnvironmentMap, settings.unk_08);
    KeepTheLower(capabilities.carEnvironmentMapUpdate, settings.unk_0c);
    KeepTheLower(capabilities.unk_08, settings.unk_10);
    KeepTheLower(capabilities.unk_0c, settings.unk_14);
    KeepTheLower(capabilities.unk_10, settings.unk_18);
    KeepTheLower(capabilities.unk_14, settings.unk_1c);
    KeepTheLower(capabilities.unk_18, settings.unk_20);
    KeepTheLower(capabilities.roadReflection, settings.unk_24);
    KeepTheLower(capabilities.unk_20, settings.unk_28);
    KeepTheLower(capabilities.motionBlur, settings.unk_2c);
    KeepTheLower(capabilities.unk_28, settings.unk_30);
    KeepTheLower(capabilities.unk_2c, settings.unk_34);
    KeepTheLower(capabilities.unk_30, settings.unk_38);
    KeepTheLower(capabilities.particleSystem, settings.unk_3c);
    settings.unk_40=NativeDepthOfFieldPolicy::Clamp(settings.unk_40,capabilities.unk_38);
    KeepTheLower(capabilities.worldLod, settings.unk_44);
    KeepTheLower(capabilities.carLod, settings.unk_48);
    KeepTheLower(capabilities.fullScreenAntialiasing, settings.unk_58);
    KeepTheLower(capabilities.unk_48, settings.unk_50);
    KeepTheLower(capabilities.overBright, settings.unk_4c);
    KeepTheLower(capabilities.unk_54, settings.unk_5c);
    KeepTheLower(capabilities.rain, settings.unk_60);
    KeepTheLower(capabilities.unk_5c, settings.unk_64);
    KeepTheLower(capabilities.textureFiltering.field_00, settings.unk_68);
    KeepTheLower(capabilities.visualTreatment, settings.unk_78);
    KeepTheLower(capabilities.shadowDetail, settings.unk_80);

    if (normalizeResolution) {
        settings.unk_6c = ::nfs::platform::resolutions::Normalize(settings.unk_6c);
    }
}


void ResetTierValues(frontend::DisplaySettings& settings, int tier, bool nativeDefaults) {
    const auto& capabilities = CapabilityLimits();

    if (nativeDefaults) settings.unk_6c = ::nfs::platform::resolutions::DefaultIndex();
    settings.unk_08 = 0;
    settings.unk_0c = 0;
    settings.unk_10 = 1;
    settings.unk_14 = 0;
    settings.unk_20 = 1;
    settings.unk_24 = 0;
    settings.unk_3c = 1;
    settings.unk_44 = 0;
    settings.unk_48 = 0;
    settings.unk_60 = 1;
    settings.unk_2c = 1;
    settings.unk_30 = 1;
    settings.unk_34 = 1;
    settings.unk_40 = 0;
    settings.unk_4c = 0;
    settings.unk_54 = 0;
    settings.unk_5c = 1;
    settings.unk_58 = 0;
    settings.unk_68 = 0;
    settings.unk_28 = 0;
    settings.unk_74 = 0;
    settings.unk_78 = 0;
    settings.unk_80 = 0;

    if (tier > 1) {
        settings.unk_10 = 2;
        settings.unk_14 = 1;
        settings.unk_44 = 1;
    }
    if (tier > 2) {
        settings.unk_08 = 1;
        settings.unk_68 = 1;
        settings.unk_24 = 1;
        settings.unk_28 = 1;
        settings.unk_3c = 1;
        settings.unk_44 = 2;
        settings.unk_5c = 1;
        settings.unk_40 = NativeDepthOfFieldPolicy::TierDefault(tier);
        settings.unk_34 = 1;
    }
    if (tier > 3) {
        settings.unk_60 = 1;
        settings.unk_50 = 1;
        settings.unk_0c = 1;
        if (nativeDefaults) {
            AdapterTuningTable::Lookup(DeviceResources::AdapterIdentity().vendorId,
                                       DeviceResources::AdapterIdentity().deviceId);
            tier = NFS_OBJ(bss_00982C00);
        }
        if (nativeDefaults) settings.unk_6c = ::nfs::platform::resolutions::DefaultIndex();
        settings.unk_58 = 1;
        settings.unk_78 = 1;
        settings.unk_80 = 1;
        settings.unk_4c = 1;
        settings.unk_30 = 1;
        settings.unk_2c = 1;
    }
    if (tier >= 4) {
        settings.unk_0c = 2;
        settings.unk_24 = 2;
        settings.unk_48 = 1;
    }
    if (capabilities.visualTreatment != 0) {
        settings.unk_78 = 1;
    }
    settings.unk_50 = 0;
    settings.unk_40 = NativeDepthOfFieldPolicy::FinalTierValue(settings.unk_40);
    settings.unk_54 = 0;

    // MEMORYSTATUSEX: 0x40 bytes, the length in the first dword and the
    // physical total as a sixty-four bit value at +0x08.  The original's
    // three-way compare against zero has a dead arm -- the high half can
    // never be below zero unsigned -- so the two live arms are all there is.
    unsigned char status[0x40];
    *reinterpret_cast<unsigned*>(status) = 0x40u;
    using MemoryStatusFn = int NFS_STDCALL(void* status);
    (*reinterpret_cast<MemoryStatusFn**>(NFS_IMPORT_AT(GlobalMemoryStatusEx)))(status);
    if (*reinterpret_cast<const unsigned*>(status + 0x0c) == 0u &&
        *reinterpret_cast<const unsigned*>(status + 0x08) < 0x19000000u) {
        settings.unk_44 = 0;
        settings.unk_48 = 0;
    }
}
}  // namespace

// 0x006C1780: clamp the live settings to the detected device limits.
void RenderSettingsPolicy::ClampToCapabilities() {
    ClampDisplaySettings(frontend::LiveDisplaySettings(), true);
}

// 0x006C1990: native defaults include adapter tuning and a default resolution.
void RenderSettingsPolicy::ResetTierDefaults() {
    ResetTierValues(frontend::LiveDisplaySettings(), NFS_OBJ(bss_00982C00), true);
}

void RenderSettingsPolicy::ApplyTierDefaultsToDraft(
    frontend::DisplaySettings& settings, unsigned tier) {
    ResetTierValues(settings, static_cast<int>(tier), false);
    if (DeviceResources::AdapterIdentity().vendorId == 0x1002u &&
        IsLegacyWindows() != 0) {
        settings.unk_58 = 0u;
    }
    ClampDisplaySettings(settings, false);
}
namespace {

// GetVersionExA through its import slot at 0x008900E0.
using GetVersionExFn = int NFS_STDCALL(void* info);

}  // namespace

// 0x006C1B60. The tier defaults put back, one setting at 0x00901808 turned off
// for an ATI part (vendor 0x1002 at 0x0093D898) on the Windows 9x line, and
// the settings clamped down; the last is a tail jump in the original.
void RenderSettingsPolicy::ApplyTierDefaults() {
    ResetTierDefaults();
    if (DeviceResources::AdapterIdentity().vendorId == 0x1002u &&
        IsLegacyWindows() != 0) {
        NFS_OBJ(data_00901808) = 0u;
    }
    ClampToCapabilities();
}

// 0x006C2760. True on the Windows 9x line: GetVersionExA asked with the
// extended structure first and the plain one when that is refused, and the
// platform word compared with 1 (VER_PLATFORM_WIN32_WINDOWS). The structure
// is cleared once, before the first call; the second only changes its size.
int RenderSettingsPolicy::IsLegacyWindows() {
    GetVersionExFn* const getVersion =
        Global<GetVersionExFn*>(NFS_IMPORT_AT(GetVersionExA));
    alignas(8) unsigned info[0x27];
    ::nfs::FillWords(info, 0u, 0x27u);
    info[0] = 0x9cu;
    if (getVersion(info) == 0) {
        info[0] = 0x94u;
        if (getVersion(info) == 0) {
            return 0;
        }
    }
    return info[4] == 1u ? 1 : 0;
}
namespace {

// Every capability object below is reached as a pointer held in a fixed slot;
// the flag the original asks each of them for is the dword at +0x10.
bool Supports(ShaderRegistry::Slot const* slot) {
    return Read<int>(*slot, 0x10) != 0;
}
int Ranked(ShaderRegistry::Slot const* slot) { return Read<int>(*slot, 0x38); }

}  // namespace

// 0x006D2100, 989 bytes.  The renderer settings at 0x00901840.. are set from
// what the device reports, and then a run of vendor and device identifier
// cases (0x00093D898 / 0x0093D89C) takes back the ones known to be broken on
// that part.  The last block caps the level count at 0x00982C3C by the worst
// of seven capability objects.
void RenderSettingsPolicy::DetectDeviceLimits() {
    auto& capabilities = CapabilityLimits();
    const unsigned vendor = DeviceResources::AdapterIdentity().vendorId;
    const unsigned device = DeviceResources::AdapterIdentity().deviceId;

    if (vendor == 0x8086u) {
        if (device == 0x2572u) {
            Global<int>(NFS_AT(data_008F944C)) = 0;
        }
        capabilities.carEnvironmentMap = 3;
        capabilities.carEnvironmentMapUpdate = 1;
    } else if (vendor == 0x102bu) {
        capabilities.carEnvironmentMap = 0;
        capabilities.carEnvironmentMapUpdate = 0;
    } else {
        capabilities.carEnvironmentMap = 3;
        capabilities.carEnvironmentMapUpdate = 1;
    }
    capabilities.unk_0c = 0;

    if (!Supports(ShaderRegistry::Cell(2)) ||
        (vendor == 0x10deu && device >= 0x170u && device <= 0x182u)) {
        capabilities.unk_18 = 0;
    } else {
        capabilities.unk_18 = Supports(ShaderRegistry::Cell(11)) ? 1 : 0;
    }

    if (!Supports(ShaderRegistry::Cell(1))) {
        capabilities.roadReflection = 0;
    } else {
        capabilities.roadReflection = (Supports(ShaderRegistry::Cell(11)) ? 1 : 0) + 2;
    }

    const bool blendConstant = DeviceResources::Capabilities().supportsBlendConstant;
    if (Supports(ShaderRegistry::Cell(11)) && Supports(ShaderRegistry::Cell(12)) &&
        blendConstant) {
        capabilities.overBright = 1;
    } else {
        capabilities.overBright = 0;
    }
    if (Supports(ShaderRegistry::Cell(11)) && blendConstant) {
        capabilities.motionBlur = 1;
    } else {
        capabilities.motionBlur = 0;
    }

    capabilities.unk_28 = 0;
    capabilities.unk_4c = 1;
    capabilities.unk_54 = 1;
    capabilities.unk_38 = NativeDepthOfFieldPolicy::DetectedLimit();
    capabilities.unk_48 = Supports(ShaderRegistry::Cell(13)) ? 1 : 0;
    capabilities.unk_5c = 1;
    capabilities.textureFiltering.field_00 = 0;
    capabilities.rain = Supports(ShaderRegistry::Cell(14)) ? 1 : 0;

    const auto& filtering = DeviceResources::Capabilities();
    if (filtering.linearMipmaps) {
        capabilities.textureFiltering.field_00 = 1;
    }
    if (filtering.minAnisotropy) {
        ++capabilities.textureFiltering.field_00;
    }

    capabilities.unk_08 = 2;
    capabilities.unk_2c = 1;
    capabilities.unk_30 = 1;
    capabilities.particleSystem = 1;
    capabilities.worldLod = 3;
    capabilities.carLod = 1;
    capabilities.unk_20 =
        Read<unsigned char>(ShaderRegistry::Read(0), 0x40) == 1u ? 1 : 0;

    const auto& textures = DeviceResources::Capabilities();
    capabilities.unk_6c = 1;
    if (textures.nonPowerOfTwoTextures && !textures.conditionalNonPowerOfTwoTextures) {
        capabilities.unk_48 = 0;
        capabilities.unk_38 = NativeDepthOfFieldPolicy::DetectedLimit();
        capabilities.fullScreenAntialiasing = 0;
        capabilities.unk_28 = 0;
        capabilities.motionBlur = 0;
        capabilities.overBright = 0;
        capabilities.roadReflection = 0;
    }
    if (!textures.textureFeatures) {
        capabilities.unk_0c = 0;
    }

    if (vendor == 0x1002u) {
        if (IsLegacyWindows() != 0) {
            capabilities.fullScreenAntialiasing = 0;
        }
        if (device == 0x5834u) {
            capabilities.roadReflection = 0;
        }
    } else if (vendor == 0x18cau) {
        capabilities.fullScreenAntialiasing = 0;
    } else if (vendor == 0x10deu) {
        if (AdapterTuningTable::Contains(vendor, device) &&
            AdapterTuningTable::Lookup(0x10deu, device) <=
                NFS_OBJ(earlySharedFloatTwo)) {
            capabilities.fullScreenAntialiasing = 0;
        }
    } else if (vendor == 0x1039u) {
        capabilities.roadReflection = 0;
    } else if (vendor == 0x8086u) {
        if (device == 0x2572u) {
            capabilities.roadReflection = 0;
        }
    } else if (vendor == 0x102bu) {
        Global<int>(NFS_AT(bss_00982C04)) = 1;
    } else if (vendor == 0x5333u && device == 0x8e00u) {
        capabilities.unk_48 = 0;
        capabilities.overBright = 0;
        capabilities.unk_28 = 0;
    }

    if (Supports(ShaderRegistry::Cell(16))) {
        capabilities.visualTreatment = 1;
        capabilities.unk_74 = 0;
    }

    int levels;
    if (Global<int>(NFS_AT(bss_00982C08)) == 0) {
        levels = Global<int>(NFS_AT(bss_00982C3C));
    } else {
        levels = Ranked(ShaderRegistry::Cell(0));
        if (Ranked(ShaderRegistry::Cell(1)) > levels) {
            levels = Ranked(ShaderRegistry::Cell(1));
        }
        if (Ranked(ShaderRegistry::Cell(3)) > levels) {
            levels = Ranked(ShaderRegistry::Cell(3));
        }
        if (Ranked(ShaderRegistry::Cell(4)) > levels) {
            levels = Ranked(ShaderRegistry::Cell(4));
        }
        if (Ranked(ShaderRegistry::Cell(18)) > levels) {
            levels = Ranked(ShaderRegistry::Cell(18));
        }
        if (Ranked(ShaderRegistry::Cell(5)) > levels) {
            levels = Ranked(ShaderRegistry::Cell(5));
        }
        if (Ranked(ShaderRegistry::Cell(6)) > levels) {
            levels = Ranked(ShaderRegistry::Cell(6));
        }
        Global<int>(NFS_AT(bss_00982C3C)) = levels;
    }

    if (levels > 2) {
        Global<int>(NFS_AT(bss_00982C3C)) = 2;
        capabilities.shadowDetail = 2;
    } else if (levels > 0) {
        capabilities.shadowDetail = 2;
    } else {
        capabilities.shadowDetail = 0;
    }
}

}  // namespace nfs::render

namespace nfs::sweep29 {
void ClampSettingsDown_6c1780() {
    render::RenderSettingsPolicy::ClampToCapabilities();
}
void ResetSettingsToTierDefaults_6c1990() {
    render::RenderSettingsPolicy::ResetTierDefaults();
}
void ApplyTierDefaults_6c1b60() {
    render::RenderSettingsPolicy::ApplyTierDefaults();
}
int IsWindows9x_6c2760() {
    return render::RenderSettingsPolicy::IsLegacyWindows();
}
void TuneSettingsForDevice_6d2100() {
    render::RenderSettingsPolicy::DetectDeviceLimits();
}
}  // namespace nfs::sweep29

NFS_BIND_CODE(0x006c1780, nfs::sweep29::ClampSettingsDown_6c1780);
NFS_DIAGNOSTIC_CODE(0x006c1780, nfs::sweep29::ClampSettingsDown_6c1780);
NFS_BIND_CODE(0x006c1990, nfs::sweep29::ResetSettingsToTierDefaults_6c1990);
NFS_DIAGNOSTIC_CODE(0x006c1990, nfs::sweep29::ResetSettingsToTierDefaults_6c1990);
NFS_BIND_CODE(0x006d2100, nfs::sweep29::TuneSettingsForDevice_6d2100);
NFS_DIAGNOSTIC_CODE(0x006d2100, nfs::sweep29::TuneSettingsForDevice_6d2100);
NFS_BIND_CODE(0x006c1b60, nfs::sweep29::ApplyTierDefaults_6c1b60);
NFS_DIAGNOSTIC_CODE(0x006c1b60, nfs::sweep29::ApplyTierDefaults_6c1b60);
NFS_BIND_CODE(0x006c2760, nfs::sweep29::IsWindows9x_6c2760);
NFS_DIAGNOSTIC_CODE(0x006c2760, nfs::sweep29::IsWindows9x_6c2760);
