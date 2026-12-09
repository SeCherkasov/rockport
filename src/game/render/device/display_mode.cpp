#include "game/render/device/resources.h"
#include "game/render/device/presentation_record.h"
#include "platform/resolutions.h"
#include "platform/render.h"
#include "platform/window.h"
#include "core/config.h"
#include "core/hook.h"
#include "core/log.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

constinit detail::PresentationRecord detail::presentationRecord{};
constinit detail::ClientAreaRect detail::clientAreaRect{};
namespace {

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The port publishes the normalized mode before writing the output words.
void StoreConfiguredDimensions(unsigned* width, unsigned* height) {
    const unsigned index = platform::resolutions::Normalize(NFS_OBJ(data_0090181C));
    NFS_OBJ(data_0090181C) = index;
    const auto mode = platform::resolutions::Get(index);
    *width = mode.width;
    *height = mode.height;
}

} // namespace

void NFS_THISCALL WriteConfiguredDimensionsEntry(void*, unsigned* width, unsigned* height) {
    StoreConfiguredDimensions(width, height);
}

void DeviceResources::ReadConfiguredDimensions(unsigned& width, unsigned& height) {
    StoreConfiguredDimensions(&width, &height);
}

int DeviceResources::BackbufferWidth() {
    return Global<volatile int>(NFS_AT(bss_00982BE4));
}

int DeviceResources::BackbufferHeight() {
    return Global<volatile int>(NFS_AT(bss_00982BE8));
}

void DeviceResources::ApplyConfiguredDisplayPolicy() {
    // This legacy flag also applies a fixed title-bar offset to the cursor.
    // SDL reports client coordinates, and borderless windows have no title bar.
#ifdef NFS_NATIVE_LINUX
    NFS_OBJ(bss_00982BF0) = 0;
#else
    NFS_OBJ(bss_00982BF0) = ::nfs::ConfiguredScreenMode() == ::nfs::ScreenMode::Windowed;
#endif
    if (::nfs::ConfiguredRenderBackend() == ::nfs::RenderBackend::Vulkan) {
        const unsigned previous = NFS_OBJ(data_00901808);
        const unsigned maximum = NFS_OBJ(data_00901890);
        // The persisted setting is signed 32-bit; zero disables MSAA. Clamp
        // the shared value so later render targets use the same device quality.
        const unsigned normalized = (previous & 0x80000000u) ? 0u
            : previous > maximum ? maximum : previous;
        if (normalized != previous) {
            NFS_OBJ(data_00901808) = normalized;
            ::nfs::LogInfo("Vulkan MSAA quality normalized: saved=0x%08x, quality=%u, maximum=%u",
                           previous, normalized, maximum);
        }
    }
}

void DeviceResources::BuildDisplayRecord(unsigned width, unsigned height) {
    auto& published = detail::Presentation();
    __builtin_memset(&published, 0, sizeof(published));

    volatile auto& record = published;
    if (Global<unsigned>(NFS_AT(bss_00982BF0)) != 0u) {
        ::nfs::platform::window::OuterRect(Global<void*>(NFS_AT(bss_00982BF4)),
                                           reinterpret_cast<void*>(NFS_AT(bss_0093DAA4)));
        ::nfs::platform::window::ClientRect(Global<void*>(NFS_AT(bss_00982BF4)),
                                           detail::ClientAreaStorage());
    }

    record.width = width;
    record.height = height;
    record.colourFormat = platform::render::gpu::Format::BGRA8;
    record.depthFormat = (Global<unsigned>(NFS_AT(bss_00982B54)) != 0u)
        ? platform::render::gpu::Format::Depth16 : platform::render::gpu::Format::Depth24Stencil8;
    record.vsync = ::nfs::VSyncEnabled();
    record.window = Global<void*>(NFS_AT(bss_00982BF4));
    record.depthEnabled = true;
    Global<unsigned>(NFS_AT(bss_00982BE8)) = height;
    Global<unsigned>(NFS_AT(bss_00982BE4)) = width;

    const int quality = static_cast<int>(NFS_OBJ(data_00901808));
    record.samples = 1;
    if (quality > 0) {
        unsigned remaining = static_cast<unsigned>(quality);
        const unsigned supported = platform::render::SupportedSampleCounts(
            Global<void*>(NFS_AT(bss_00982BD8)), NFS_OBJ(bss_00982C14), record.colourFormat);
        for (unsigned samples = 2; samples <= 16; samples <<= 1) {
            if ((supported & samples) && remaining-- == 0) {
                record.samples = samples;
                break;
            }
        }
    }
}

void DeviceResources::ConfigureDisplayMode(unsigned width, unsigned height,
                                           unsigned /*unusedRefresh*/) {
    ApplyConfiguredDisplayPolicy();
    BuildDisplayRecord(width, height);
}

} // namespace nfs::render

NFS_BIND_CODE(0x006bfab0, nfs::render::DeviceResources::ConfigureDisplayMode);
NFS_DIAGNOSTIC_CODE(0x006bfab0, nfs::render::DeviceResources::ConfigureDisplayMode);
NFS_BIND_CODE(0x006c27d0, nfs::render::WriteConfiguredDimensionsEntry);
NFS_DIAGNOSTIC_CODE(0x006c27d0, nfs::render::WriteConfiguredDimensionsEntry);
NFS_BIND_CODE(0x006c28b0, nfs::render::WriteConfiguredDimensionsEntry);
NFS_DIAGNOSTIC_CODE(0x006c28b0, nfs::render::WriteConfiguredDimensionsEntry);
