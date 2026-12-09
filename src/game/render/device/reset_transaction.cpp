#include "platform/render/materials.h"
#include "game/render/device/resources.h"
#include "game/render/device/presentation_record.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/device/render_settings_policy.h"
#include "game/render/device/render_state.h"
#include "game/render/device/occlusion_queries.h"
#include "game/render/geometry/quad_buffers.h"
#include "game/render/shaders/shader_resources.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/textures/frontend_textures.h"
#include "game/render/textures/render_targets.h"
#include "platform/resolutions.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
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

constexpr auto kDevice = NFS_DATA_LOCATION(bss_00982BDC);

void* EffectAt(unsigned index) {
    void* const holder = ShaderRegistry::ReadVolatile(index);
    return Read<void*>(reinterpret_cast<unsigned>(holder) + 0x48u);
}

int ResetPublishedDevice() {
    void* const device = Read<void*>(NFS_LOCATION_ADDRESS(kDevice));
    return platform::render::ResetDevice(
        device, detail::Presentation());
}

} // namespace

void DeviceResources::PrepareDeviceReset() {
    RenderSettingsPolicy::DetectDeviceLimits();
    for (unsigned index = 0; index < ShaderRegistry::SlotCount; ++index) {
        platform::render::InvalidateMaterial(static_cast<::nfs::platform::render::Material*>(EffectAt(index)));
    }
    ReleaseRenderResources();
    OcclusionQueries::Release(OcclusionQueries::Global());
    ReleaseDeviceObjects();

    auto& quadBuffer = QuadBuffers::Global();
    if (quadBuffer.locked != 0u) {
        void* const buffer = quadBuffer.vertices;
        if (buffer != nullptr) {
            platform::render::UnlockBuffer(buffer);
            quadBuffer.locked = 0;
        }
    }
    QuadBuffers::Draw(QuadBuffers::Global());
    void* const buffer = quadBuffer.vertices;
    if (buffer != nullptr) {
        // The slot is not cleared here; its replacement belongs to the rebuild.
        platform::render::ReleaseObject(buffer);
    }
}

int DeviceResources::ResetWithFallback() {
    // Both initial attempts run. The first reply does not gate the second.
    ResetPublishedDevice();
    int result = ResetPublishedDevice();
    if (result == 0) { return result; }

    if (Read<int>(NFS_AT(data_00901808)) > 0) {
        Write<unsigned>(NFS_AT(data_00901808), 0u);
    }
    unsigned width;
    unsigned height;
    DeviceResources::ReadConfiguredDimensions(width, height);
    const unsigned mode = platform::resolutions::CurrentRefresh();
    ConfigureDisplayMode(width, height, mode);

    for (unsigned attempt = 0; attempt < 3u; ++attempt) {
        result = ResetPublishedDevice();
        if (result == 0) { return result; }
    }

    unsigned level = Read<unsigned>(NFS_AT(data_0090181C));
    while (level != 0u) {
        // DEC and the publication are DWORD operations, including wraparound.
        --level;
        Write<unsigned>(NFS_AT(data_0090181C), level);
        DeviceResources::ReadConfiguredDimensions(width, height);
        const unsigned reducedMode = platform::resolutions::Get(level).refresh;
        ConfigureDisplayMode(width, height, reducedMode);
        result = ResetPublishedDevice();
        if (result == 0) { return result; }
        // Mode and reset callbacks can change the published level.
        level = Read<unsigned>(NFS_AT(data_0090181C));
    }
    return result;
}

void DeviceResources::RebuildAfterDeviceReset() {
    OcclusionQueries::Initialize(OcclusionQueries::Global());
    RenderTargets::Create();
    FrontendTextures::QueueCubeMap();
    unsigned first = 0u;
    unsigned second = 0x400u;
    QuadBuffers::Create(QuadBuffers::Global(), first, second);
    RenderState::ApplyDefaults();

    for (unsigned index = 0; index < ShaderRegistry::SlotCount; ++index) {
        platform::render::InvalidateMaterial(static_cast<::nfs::platform::render::Material*>(EffectAt(index)));
        // Reset can replace the holder. Bind parameters on the fresh object.
        auto* const holder = ShaderRegistry::ReadVolatile(index);
        ShaderResources::BindParameters(*holder);
    }
}

int DeviceResources::ResetDevice() {
    PrepareDeviceReset();
    const int result = ResetWithFallback();
    if (result == 0) { RebuildAfterDeviceReset(); }
    return result;
}

} // namespace nfs::render

NFS_BIND_CODE(0x006db0d0, nfs::render::DeviceResources::ResetDevice);
NFS_DIAGNOSTIC_CODE(0x006db0d0, nfs::render::DeviceResources::ResetDevice);
