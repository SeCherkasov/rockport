#include "game/render/device/render_settings_policy.h"
#include "game/render/device/resources.h"
#include "platform/resolutions.h"
#include "platform/render.h"
#include "core/config.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// 0x006C1510: publish native display, multisampling and shadow-depth choices.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The native renderer catalog and selected adapter.
constexpr auto kRenderer = NFS_DATA_LOCATION(bss_00982BD8);
constexpr auto kAdapter = NFS_DATA_LOCATION(bss_00982C14);

// The six sizes, the flag each one gets and the refresh rate kept for it.

// The two answers the tail leaves behind.
constexpr auto kQuality = NFS_DATA_LOCATION(data_00901890);
constexpr auto kDepthKind = NFS_DATA_LOCATION(bss_00982C08);

// The threshold 0x006CB190's answer is measured against.

constexpr unsigned kVendorAti = 0x1002u;

// 0x006C2760: cdecl, no arguments. Still the original's.
using AskFn = int();

}  // namespace

void ProbeDisplayModes_6c1510() {
    void* device = Global<void*>(NFS_LOCATION_ADDRESS(kRenderer));
    ::nfs::platform::render::AdapterCapabilities(
        device, 0u, &::nfs::render::DeviceResources::Capabilities());

    device = Global<void*>(NFS_LOCATION_ADDRESS(kRenderer));
    ::nfs::platform::render::QueryAdapter(
        device, Global<unsigned>(NFS_LOCATION_ADDRESS(kAdapter)),
        &::nfs::render::DeviceResources::AdapterIdentity());

    ::nfs::platform::resolutions::Initialize(device, Global<unsigned>(NFS_LOCATION_ADDRESS(kAdapter)));

    device = Global<void*>(NFS_LOCATION_ADDRESS(kRenderer));
    const unsigned supported = ::nfs::platform::render::SupportedSampleCounts(
        device, Global<unsigned>(NFS_LOCATION_ADDRESS(kAdapter)),
        ::nfs::platform::render::gpu::Format::BGRA8);
    unsigned choices = 0;
    for (unsigned samples = 2; samples <= 16; samples <<= 1)
        if (supported & samples) ++choices;
    Global<unsigned>(NFS_LOCATION_ADDRESS(kQuality)) = choices ? choices - 1 : 0;

    if (::nfs::render::DeviceResources::AdapterIdentity().vendorId == kVendorAti &&
        ::nfs::render::RenderSettingsPolicy::IsLegacyWindows() != 0) {
        Global<unsigned>(NFS_LOCATION_ADDRESS(kQuality)) = 0u;
    }

    // The default shadow map uses depth/stencil independently of PCI vendor.
    Global<unsigned>(NFS_LOCATION_ADDRESS(kDepthKind)) = 0u;
    device = Global<void*>(NFS_LOCATION_ADDRESS(kRenderer));
    if (::nfs::platform::render::SupportsFormat(
            device, Global<unsigned>(NFS_LOCATION_ADDRESS(kAdapter)),
            ::nfs::platform::render::gpu::Format::Depth24Stencil8)) {
        Global<unsigned>(NFS_LOCATION_ADDRESS(kDepthKind)) = 1u;
    }

}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006c1510, nfs::frontend::ProbeDisplayModes_6c1510);
NFS_DIAGNOSTIC_CODE(0x006c1510, nfs::frontend::ProbeDisplayModes_6c1510);
