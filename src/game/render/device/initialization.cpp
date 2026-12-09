#include "platform/render/scene_inputs.h"
#include "game/render/device/resources.h"
#include "platform/imports.h"
#include "game/render/device/render_settings_policy.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void PublishSettingsToRegistry_6c1f10();
}

namespace nfs::render {

constinit platform::render::DeviceFeatures DeviceResources::capabilities_{};
constinit platform::render::AdapterInfo DeviceResources::adapterIdentity_{};


namespace {

template<class T>
struct __attribute__((may_alias)) Cell { T value; };

template<class T>
T Read(unsigned address) {
    return reinterpret_cast<volatile Cell<T>*>(address)->value;
}

template<class T>
void Write(unsigned address, T value) {
    reinterpret_cast<volatile Cell<T>*>(address)->value = value;
}

// Public GetVersionExA output packet. Only size and majorVersion are used here.
struct VersionInfo {
    unsigned size;
    unsigned majorVersion;
    unsigned unk08[35];
};
using GetVersion = unsigned NFS_STDCALL(void* info);

} // namespace

unsigned DeviceResources::RefreshCompatibilityFlag() {
    VersionInfo info;
    info.size = sizeof(info);
    (*reinterpret_cast<GetVersion**>(NFS_IMPORT_AT(GetVersionExA)))(&info);
    const unsigned major = info.majorVersion;
    const unsigned initialized = Read<unsigned>(NFS_AT(bss_00982BFC));
    Write<unsigned char>(NFS_AT(bss_00982C40), major != 4u ? 1u : 0u);
    return initialized;
}

void DeviceResources::InitializeCapabilities() {
    void* const device = Read<void*>(NFS_AT(bss_00982BDC));
    platform::render::DeviceCapabilities(device, &Capabilities());
    RenderSettingsPolicy::DetectDeviceLimits();
    if (Read<int>(NFS_AT(data_00901820)) == 1) {
        RenderSettingsPolicy::SettleAdapterQuality();
        ::nfs::Named<void()>(&::nfs::frontend::PublishSettingsToRegistry_6c1f10)();
    }
}

void DeviceResources::DisableInitialLights() {
    unsigned count = VolatileCapabilities().lightCount;
    if (count == 0xffffffffu) { return; }
    unsigned index = 0;
    while (index < count) {
        void* const device = Read<void*>(NFS_AT(bss_00982BDC));
        platform::render::EnableSceneLight(device, index, false);
        // The callback can replace the device and change the remaining count.
        count = VolatileCapabilities().lightCount;
        ++index;
    }
}

void DeviceResources::InitializeOnce() {
    // Compatibility is refreshed on every call; only resource setup is guarded.
    const unsigned initialized = RefreshCompatibilityFlag();
    if (initialized == 0u) {
        InitializeCapabilities();
        DisableInitialLights();
    }
    // Publish completion after all callbacks; a pre-existing value is normalized.
    Write<unsigned>(NFS_AT(bss_00982BFC), 1u);
}

} // namespace nfs::render

NFS_BIND_CODE(0x006df9c0, nfs::render::DeviceResources::InitializeOnce);
NFS_DIAGNOSTIC_CODE(0x006df9c0, nfs::render::DeviceResources::InitializeOnce);
