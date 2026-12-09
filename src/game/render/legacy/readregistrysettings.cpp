#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/installation_registry_keys.h"
#include "game/render/original_data/video_registry_keys.h"
#include "platform/resolutions.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/settings/live_display_settings.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// ReadRegistrySettings, zPlatform.obj.

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x006C1C00, 770 bytes, cdecl, no arguments, plain `ret`. One caller,
// 0x006E69F0.
//
// Reads nineteen values out of HKLM\Software\EA Games\Need for Speed Most
// Wanted straight into nineteen globals. RegOpenKeyExA is 0x00890004,
// RegQueryValueExA 0x00890010 and RegCloseKey 0x00890008; the original calls
// all three through their import slots, which is what `Global<Fn*>` says.
//
// If the key does not open, the body returns at once and the globals keep
// whatever they held.
//
// The original keeps two scratch words in its frame and hands one to the
// query as the type and the other as the size, swapping which is which from
// call to call. Both are set to four in front of every call and neither is
// read afterwards, so the two are written here as two locals reset each time.
namespace {

using OpenKeyFn = long NFS_STDCALL(void* root, const char* subkey, unsigned options,
                                   unsigned access, void** result);
using QueryValueFn = long NFS_STDCALL(void* key, const char* name, unsigned* reserved,
                                      unsigned* type, void* data, unsigned* size);
using CloseKeyFn = long NFS_STDCALL(void* key);

constexpr unsigned kRegOpenKeyEx = 0x00890004u;
constexpr unsigned kRegQueryValueEx = 0x00890010u;
constexpr unsigned kRegCloseKey = 0x00890008u;

}  // namespace

void ReadRegistrySettings_6c1c00() {
    void* key = nullptr;
    if (Global<OpenKeyFn*>(NFS_IMPORT_AT(RegOpenKeyExA))(reinterpret_cast<void*>(0x80000002u),
                                          reinterpret_cast<const char*>(NFS_AT(installationRegistrySubkey)),
                                          0u, 0x20019u, &key) != 0) {
        return;
    }

    QueryValueFn* const query = Global<QueryValueFn*>(NFS_IMPORT_AT(RegQueryValueExA));

    // The name of the value, and the global the four bytes land in.
    struct Wanted {
        unsigned name;
        unsigned destination;
    };
    static const Wanted kWanted[] = {
        {NFS_AT(installationVersionValueName),
         reinterpret_cast<unsigned>(&frontend::LiveDisplaySettings().registryVersion)},  // VERSION
        {NFS_AT(sizeFieldToken), NFS_AT(data_009017B4)},  // SIZE
        {::nfs::render::video_registry::kCarEnvironmentMapEnabled.Address(), NFS_AT(data_009017B8)},  // g_CarEnvironmentMapEnable
        {::nfs::render::video_registry::kCarEnvironmentMapUpdateData.Address(), NFS_AT(data_009017BC)},  // g_CarEnvironmentMapUpdateData
        {::nfs::render::video_registry::kRoadReflectionEnabled.Address(), NFS_AT(data_009017D4)},  // g_RoadReflectionEnable
        {::nfs::render::video_registry::kMotionBlurEnabled.Address(), NFS_AT(data_009017DC)},  // g_MotionBlurEnable
        {::nfs::render::video_registry::kParticleSystemEnabled.Address(), NFS_AT(data_009017EC)},  // g_ParticleSystemEnable
        {::nfs::render::video_registry::kWorldLodLevel.Address(), NFS_AT(data_009017F4)},  // g_WorldLodLevel
        {::nfs::render::video_registry::kCarLodLevel.Address(), NFS_AT(data_009017F8)},  // g_CarLodLevel
        {::nfs::render::video_registry::kOverBrightEnabled.Address(), NFS_AT(data_009017FC)},  // g_OverBrightEnable
        {::nfs::render::video_registry::kAntiAliasing.Address(), NFS_AT(data_00901808)},  // g_FSAALevel
        {::nfs::render::video_registry::kRainEnabled.Address(), NFS_AT(data_00901810)},  // g_RainEnable
        {::nfs::render::video_registry::kTextureFiltering.Address(), NFS_AT(data_00901818)},  // g_TextureFiltering
        {::nfs::render::video_registry::kRacingResolution.Address(), NFS_AT(data_0090181C)},  // g_RacingResolution
        {::nfs::render::video_registry::kPerformanceLevel.Address(), NFS_AT(bss_00982C00)},  // g_PerformanceLevel
        {::nfs::render::video_registry::kShadowDetail.Address(), NFS_AT(data_00901830)},  // g_ShadowDetail
        {::nfs::render::video_registry::kVisualTreatment.Address(), NFS_AT(data_00901828)},  // g_VisualTreatment
        {NFS_AT(rdata_008AEA28), NFS_AT(bss_00982C78)},  // VTMode
    };

    for (const Wanted& wanted : kWanted) {
        unsigned type = 4u;
        unsigned size = 4u;
        if (wanted.destination == NFS_AT(data_0090181C)) {
            unsigned packed = 0;
            if (query(key, reinterpret_cast<const char*>(wanted.name), nullptr, &type, &packed, &size) == 0 && type == 4u && size == 4u)
                NFS_OBJ(data_0090181C) = ::nfs::platform::resolutions::DecodeStored(packed);
        } else {
            query(key, reinterpret_cast<const char*>(wanted.name), nullptr, &type,
                  reinterpret_cast<void*>(wanted.destination), &size);
        }
    }

    Global<CloseKeyFn*>(NFS_IMPORT_AT(RegCloseKey))(key);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c1c00, nfs::render::ReadRegistrySettings_6c1c00);
NFS_DIAGNOSTIC_CODE(0x006c1c00, nfs::render::ReadRegistrySettings_6c1c00);
