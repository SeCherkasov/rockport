#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/installation_registry_keys.h"
#include "game/render/original_data/video_registry_keys.h"
#include "platform/resolutions.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/settings/live_display_settings.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// 0x006C1F10, 546 bytes, cdecl, bare `ret` -- no arguments. Three callers:
// 0x00510300, 0x006DB6C0 and 0x006DF9C0.
//
// The frame is one word: `push ecx` at 0x006C1F10 reserves the slot the key
// handle lands in, `lea eax,[esp+0x4]` addresses it and the matching `pop ecx`
// at 0x006C2130 takes it back.
//
// Everything the body calls is an import, read out of the table at 0x00890000
// -- 0x00890000 RegCreateKeyA, 0x00890004 RegOpenKeyExA, 0x00890008
// RegCloseKey, 0x0089000C RegSetValueExA -- and each is called through the
// slot, which is what the original does and what the pointer there is for.
// The address of RegSetValueExA is read once into esi and reused for all
// nineteen writes; the handle, by contrast, is read back out of the frame
// before every one of them.
//
// The key is HKEY_LOCAL_MACHINE\Software\EA Games\Need for Speed Most Wanted,
// opened with KEY_ALL_ACCESS. A failure creates it and opens it again, and a
// second failure is the end of the body -- nothing is written and nothing is
// closed. The handle the create call leaves in the slot is overwritten by the
// reopen and never given back; the original does the same.
//
// Every value is a four-byte REG_DWORD read straight out of the global that
// holds it. The nineteen names and the nineteen globals are the table below,
// in the order the original writes them.

namespace nfs::frontend {
namespace {

// RegOpenKeyExA(hKey, lpSubKey, ulOptions, samDesired, phkResult).
using OpenKeyFn = long NFS_STDCALL(void* root, const char* subkey,
                                   unsigned options, unsigned access,
                                   void** result);
// RegCreateKeyA(hKey, lpSubKey, phkResult).
using CreateKeyFn = long NFS_STDCALL(void* root, const char* subkey,
                                     void** result);
// RegSetValueExA(hKey, lpValueName, Reserved, dwType, lpData, cbData).
using SetValueFn = long NFS_STDCALL(void* key, const char* name,
                                    unsigned reserved, unsigned type,
                                    const void* data, unsigned size);
// RegCloseKey(hKey).
using CloseKeyFn = long NFS_STDCALL(void* key);

constexpr unsigned kCreateKey = 0x00890000u;
constexpr unsigned kOpenKeyEx = 0x00890004u;
constexpr unsigned kCloseKey = 0x00890008u;
constexpr unsigned kSetValueEx = 0x0089000cu;

// HKEY_LOCAL_MACHINE, and the KEY_ALL_ACCESS the original asks for.
constexpr unsigned kLocalMachine = 0x80000002u;
constexpr unsigned kAllAccess = 0x000f003fu;
// REG_DWORD, and the four bytes each value takes.
constexpr unsigned kDword = 4u;
constexpr unsigned kWordSize = 4u;

// "Software\\EA Games\\Need for Speed Most Wanted".
constexpr auto kSubKey = NFS_DATA_LOCATION(installationRegistrySubkey);

struct Entry {
    unsigned name;
    unsigned data;
};

// 0x006C1F73 .. 0x006C2122, in the order the original writes them.
const Entry kEntries[] = {
    {NFS_AT(installationVersionValueName), reinterpret_cast<unsigned>(&LiveDisplaySettings().registryVersion)},  // "VERSION"
    {NFS_AT(sizeFieldToken), NFS_AT(data_009017B4)},  // "SIZE"
    {::nfs::render::video_registry::kCarEnvironmentMapEnabled.Address(), NFS_AT(data_009017B8)},  // "g_CarEnvironmentMapEnable"
    {::nfs::render::video_registry::kCarEnvironmentMapUpdateData.Address(), NFS_AT(data_009017BC)},  // "g_CarEnvironmentMapUpdateData"
    {::nfs::render::video_registry::kRoadReflectionEnabled.Address(), NFS_AT(data_009017D4)},  // "g_RoadReflectionEnable"
    {::nfs::render::video_registry::kMotionBlurEnabled.Address(), NFS_AT(data_009017DC)},  // "g_MotionBlurEnable"
    {::nfs::render::video_registry::kParticleSystemEnabled.Address(), NFS_AT(data_009017EC)},  // "g_ParticleSystemEnable"
    {::nfs::render::video_registry::kWorldLodLevel.Address(), NFS_AT(data_009017F4)},  // "g_WorldLodLevel"
    {::nfs::render::video_registry::kCarLodLevel.Address(), NFS_AT(data_009017F8)},  // "g_CarLodLevel"
    {::nfs::render::video_registry::kOverBrightEnabled.Address(), NFS_AT(data_009017FC)},  // "g_OverBrightEnable"
    {::nfs::render::video_registry::kAntiAliasing.Address(), NFS_AT(data_00901808)},  // "g_FSAALevel"
    {::nfs::render::video_registry::kRainEnabled.Address(), NFS_AT(data_00901810)},  // "g_RainEnable"
    {::nfs::render::video_registry::kTextureFiltering.Address(), NFS_AT(data_00901818)},  // "g_TextureFiltering"
    {::nfs::render::video_registry::kRacingResolution.Address(), NFS_AT(data_0090181C)},  // "g_RacingResolution"
    {NFS_AT(rdata_008AEBAC), NFS_AT(data_00901820)},  // "FirstTime"
    {::nfs::render::video_registry::kPerformanceLevel.Address(), NFS_AT(bss_00982C00)},  // "g_PerformanceLevel"
    {::nfs::render::video_registry::kShadowDetail.Address(), NFS_AT(data_00901830)},  // "g_ShadowDetail"
    {::nfs::render::video_registry::kVisualTreatment.Address(), NFS_AT(data_00901828)},  // "g_VisualTreatment"
};

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void* Root() {
    return reinterpret_cast<void*>(kLocalMachine);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

void PublishSettingsToRegistry_6c1f10() {
    void* key = nullptr;

    OpenKeyFn* const open = Global<OpenKeyFn*>(NFS_IMPORT_AT(RegOpenKeyExA));
    if (open(Root(), Text(NFS_LOCATION_ADDRESS(kSubKey)), 0u, kAllAccess, &key) != 0) {
        Global<CreateKeyFn*>(NFS_IMPORT_AT(RegCreateKeyA))(Root(), Text(NFS_LOCATION_ADDRESS(kSubKey)), &key);
        if (open(Root(), Text(NFS_LOCATION_ADDRESS(kSubKey)), 0u, kAllAccess, &key) != 0) {
            return;
        }
    }

    SetValueFn* const set = Global<SetValueFn*>(NFS_IMPORT_AT(RegSetValueExA));
    for (const Entry& entry : kEntries) {
        const unsigned packed = ::nfs::platform::resolutions::EncodeStored(NFS_OBJ(data_0090181C));
        const void* value = entry.data == NFS_AT(data_0090181C)
            ? static_cast<const void*>(&packed) : reinterpret_cast<const void*>(entry.data);
        set(key, Text(entry.name), 0u, kDword, value, kWordSize);
    }

    Global<CloseKeyFn*>(NFS_IMPORT_AT(RegCloseKey))(key);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006c1f10, nfs::frontend::PublishSettingsToRegistry_6c1f10);
NFS_DIAGNOSTIC_CODE(0x006c1f10, nfs::frontend::PublishSettingsToRegistry_6c1f10);
